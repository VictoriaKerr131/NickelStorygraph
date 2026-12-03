use std::error::Error;
use std::fmt;
use std::fs::OpenOptions;
use std::io::Write;
use std::sync::{LazyLock, Mutex};

use anyhow::{Context, Result};
use chrono::Local;
use itertools::Itertools;
use serde_json::json;

use crate::config::CONFIG;
use crate::isbn::get_isbn;
use crate::storygraph::{self, Book, title_match_score};

#[allow(clippy::crate_in_macro_def)]
#[macro_export]
macro_rules! debug_log {
  ($($t:tt)*) => {{
    crate::utils::debug_log_inner(&format!($($t)*));
  }};
}

#[allow(clippy::crate_in_macro_def)]
#[macro_export]
macro_rules! log {
  ($($t:tt)*) => {{
    let msg = format!($($t)*);
    crate::utils::debug_log_inner(&msg);
    println!("{}", msg);
  }};
}

pub static VERSION: LazyLock<&str> = LazyLock::new(|| option_env!("VERSION").unwrap_or(env!("CARGO_PKG_VERSION")));

// In-memory buffer for the current CLI invocation; flushed to disk by write_logfile().
static LOG: LazyLock<Mutex<String>> = LazyLock::new(|| Mutex::new(String::new()));

pub fn debug_log_inner(msg: &str) {
  LOG
    .lock()
    .unwrap()
    .push_str(&format!("{} {msg}\n", Local::now().format("%c")));
}

/// Appends the current invocation's log buffer to a single persistent log file.
/// All CLI calls share one file so the full session history is in one place.
pub fn write_logfile() {
  let res = || -> Result<()> {
    let log_path = std::env::current_exe()
      .context("Failed to get current binary path")?
      .as_path()
      .parent()
      .context("Failed to get current binary directory")?
      .join("nickelstorygraph.log");

    let mut file = OpenOptions::new()
      .create(true)
      .append(true)
      .open(log_path)
      .context("Failed to open log file")?;

    file
      .write_all(LOG.lock().unwrap().as_bytes())
      .context("Failed to write log file")
  }();

  if let Err(e) = res {
    eprintln!(
      "Encountered an unexpected error. Please report this.<br><br>{:#}",
      e.chain().join("<br>> ")
    );
  }
}

/// Returns `(book_slug, isbns)`. If `linked_id` is set, returns it directly.
/// Otherwise extracts ISBNs from the Kobo content ID (EPUB path).
pub fn normalize_identifiers(linked_id: Option<String>, content_id: Option<&str>) -> (String, Vec<String>) {
  match (linked_id, content_id) {
    (Some(id), _) if !id.is_empty() => (id, Vec::new()),
    (_, Some(content_id)) => (String::new(), get_isbn(content_id)),
    _ => panic!("One of --content-id or --linked-id is required"),
  }
}

/// Removes emoji, which the Kobo's fonts can't show (they render as empty squares),
/// and tidies the spaces they leave behind. Line breaks are kept.
pub fn strip_emoji(s: &str) -> String {
  let is_emoji = |c: char| {
    matches!(c as u32,
      0x1F000..=0x1FAFF    // emoji, pictographs, flags, skin tones
      | 0x2600..=0x27BF    // misc symbols and dingbats (☀ ✨ ❤ ✅)
      | 0x2B00..=0x2BFF    // misc symbols and arrows (⭐ ⬆)
      | 0x2300..=0x23FF    // misc technical (⌛ ⏰ ⏳)
      | 0xFE00..=0xFE0F    // variation selectors
      | 0x200D             // zero-width joiner
      | 0x20E3             // combining keycap
      | 0xE0000..=0xE007F  // tags (subdivision flags)
    )
  };

  let mut out = String::with_capacity(s.len());
  for c in s.chars().filter(|&c| !is_emoji(c)) {
    if c == ' ' && (out.is_empty() || out.ends_with(' ') || out.ends_with('\n')) {
      continue;
    }
    if c == '\n' && out.ends_with(' ') {
      out.pop();
    }
    out.push(c);
  }
  out.trim().to_owned()
}

/// The book's (title, author) from the Kobo database.
pub fn kobo_title(content_id: Option<&str>) -> Option<(String, String)> {
  use rusqlite::{Connection, OpenFlags};

  let content_id = content_id?;
  let conn = Connection::open_with_flags(&CONFIG.sqlite_path, OpenFlags::SQLITE_OPEN_READ_ONLY).ok()?;
  conn
    .query_row(
      "SELECT Title, Attribution FROM content WHERE ContentID = ? LIMIT 1",
      [content_id],
      |row| Ok((row.get::<_, String>(0)?, row.get::<_, String>(1).unwrap_or_default())),
    )
    .ok()
}

/// Finds a book on StoryGraph from its EPUB/database ISBNs, trying each in turn
/// (ISBN-13 first), then falls back to a title + author search. `meta` is the
/// book's (title, author) from the Kobo database.
pub fn find_book(isbns: &[String], meta: Option<&(String, String)>) -> Option<Book> {
  isbns
    .iter()
    .find_map(|isbn| {
      let result = storygraph::find_by_isbn(isbn).ok().flatten()?;
      // Reject ISBN results that don't match the Kobo title — the EPUB's ISBN metadata
      // sometimes points to a different book (e.g. a sampler or wrong edition).
      if let Some((title, _)) = meta {
        if title_match_score(title, &result.title) < 0.3 {
          return None;
        }
      }
      Some(result)
    })
    .or_else(|| {
      let (title, author) = meta?;
      let results = storygraph::search(&format!("{title} {author}")).ok()?;
      best_title_match(results, title)
    })
}

/// The StoryGraph book ID a command should act on: the edition of the book that's
/// on the user's shelf (see `shelved_book_id`), starting from `linked_id` when the
/// book is linked, otherwise from `find_book()` moved to its digital edition.
/// Emits BOOK_NOT_FOUND and exits when nothing matches.
pub fn resolve_book_id(linked_id: Option<String>, content_id: Option<&str>) -> Result<String> {
  let (book_id, isbns) = normalize_identifiers(linked_id, content_id);
  let meta = kobo_title(content_id);

  let book_id = if !book_id.is_empty() {
    book_id
  } else {
    match find_book(&isbns, meta.as_ref()) {
      Some(book) if is_shelved(&book) => return Ok(book.book_id),
      Some(book) => storygraph::prefer_digital_edition(&book, kobo_language(content_id).as_deref())?,
      None => book_not_found("Couldn't find this book on StoryGraph. Please link it manually."),
    }
  };

  shelved_book_id(&book_id, meta.as_ref())
}

/// Whether a found book is already the user's shelved edition (search shows the
/// user's own edition of each work), so no other edition needs looking for.
pub fn is_shelved(book: &Book) -> bool {
  if let Some(status) = book.status {
    debug_log!("{} is already on the user's shelf (status {status}): using it as is", book.book_id);
  }
  book.status.is_some()
}

/// The edition of `book_id`'s work that the user has shelved, so changes go to
/// whichever edition they've selected on StoryGraph (e.g. an audiobook they
/// switched to) rather than adding the Kobo edition as a second entry. Checks the
/// currently-reading/paused shelf first, then search results (any status).
/// Returns `book_id` when no edition is shelved. Never changes the book's link.
pub fn shelved_book_id(book_id: &str, meta: Option<&(String, String)>) -> Result<String> {
  let title = meta.map(|(title, _)| title.as_str());
  if let Some(id) = storygraph::shelved_edition(book_id, title)? {
    return Ok(id);
  }
  Ok(match meta {
    Some((title, author)) => storygraph::searched_edition(book_id, title, author)?.unwrap_or_else(|| book_id.to_owned()),
    None => book_id.to_owned(),
  })
}

/// Picks the best match from `results` for `title`, requiring a near-exact match (≥ 90%
/// of meaningful query words present). This runs with no confirmation step, so it must be
/// strict enough to reject other volumes/editions of the same series (which can otherwise
/// share every word but a volume number) rather than silently linking the wrong book.
/// Returns None if nothing scores well enough.
fn best_title_match(results: Vec<Book>, title: &str) -> Option<Book> {
  results
    .into_iter()
    .filter_map(|book| {
      let score = title_match_score(title, &book.title);
      if score >= 0.9 { Some((book, score)) } else { None }
    })
    .max_by(|(_, a), (_, b)| a.partial_cmp(b).unwrap_or(std::cmp::Ordering::Equal))
    .map(|(book, _)| book)
}

/// The book's language from the Kobo database, as StoryGraph names it in its
/// editions filter ("english"). The database holds the EPUB's language code
/// ("en", "en-US", "eng") or sometimes the name itself. None if unknown.
pub fn kobo_language(content_id: Option<&str>) -> Option<String> {
  use rusqlite::{Connection, OpenFlags};

  let content_id = content_id?;
  let conn = Connection::open_with_flags(&CONFIG.sqlite_path, OpenFlags::SQLITE_OPEN_READ_ONLY).ok()?;
  let raw: String = conn
    .query_row(
      "SELECT Language FROM content WHERE ContentID = ? LIMIT 1",
      [content_id],
      |row| row.get::<_, Option<String>>(0),
    )
    .ok()??;

  let code = raw.trim().to_lowercase();
  let primary = code.split(['-', '_']).next().unwrap_or_default();
  let name = match primary {
    "en" | "eng" | "english" => "english",
    "fr" | "fre" | "fra" | "french" => "french",
    "de" | "ger" | "deu" | "german" => "german",
    "es" | "spa" | "spanish" => "spanish",
    "it" | "ita" | "italian" => "italian",
    "pt" | "por" | "portuguese" => "portuguese",
    "nl" | "dut" | "nld" | "dutch" => "dutch",
    "sv" | "swe" | "swedish" => "swedish",
    "da" | "dan" | "danish" => "danish",
    "no" | "nb" | "nn" | "nor" | "nob" | "norwegian" => "norwegian",
    "fi" | "fin" | "finnish" => "finnish",
    "pl" | "pol" | "polish" => "polish",
    "ja" | "jpn" | "japanese" => "japanese",
    "zh" | "chi" | "zho" | "chinese" => "chinese",
    _ => {
      debug_log!("kobo_language({content_id}): unrecognised language {raw:?}, not filtering by it");
      return None;
    }
  };
  Some(name.to_owned())
}

/// Emits a BOOK_NOT_FOUND JSON error to stdout and exits cleanly.
/// Used when a book can't be found by ISBN or linked ID so the hook
/// can show a user-facing message without treating it as a crash.
pub fn book_not_found(msg: &str) -> ! {
  log!(
    "BEGIN_JSON\n{}",
    json!({ "error_code": "BOOK_NOT_FOUND", "message": msg })
  );

  if CONFIG.debug {
    write_logfile();
  }

  std::process::exit(0);
}

/// An expected, user-facing error (expired login, Cloudflare check, …). main.rs
/// shows its message as is instead of "Encountered an unexpected error".
#[derive(Debug)]
pub struct UserError(pub String);

impl fmt::Display for UserError {
  fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
    f.write_str(&self.0)
  }
}

impl Error for UserError {}
