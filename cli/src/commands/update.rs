use anyhow::Result;
use argh::FromArgs;
use serde_json::json;

use crate::log;
use crate::storygraph;
use crate::utils::{VERSION, book_not_found, find_book, is_shelved, kobo_language, kobo_title, normalize_identifiers, shelved_book_id};

/// Update reading progress for a book.
#[derive(FromArgs, PartialEq, Debug)]
#[argh(subcommand, name = "update")]
pub struct Update {
  /// storygraph book slug
  #[argh(option)]
  pub linked_id: Option<String>,

  /// kobo content ID
  #[argh(option)]
  pub content_id: Option<String>,

  /// progress percentage (0–100)
  #[argh(option)]
  pub value: u32,

  /// the user agreed to start a reread if the book is finished on StoryGraph
  #[argh(switch)]
  pub reread: bool,
}

pub fn run(args: Update) -> Result<()> {
  log!("{} {:?}", &*VERSION, args);

  let content_id = args.content_id.clone();
  let (book_id, isbns) = normalize_identifiers(args.linked_id, content_id.as_deref());
  let meta = kobo_title(content_id.as_deref());
  let title = meta.as_ref().map(|(title, _)| title.as_str());

  // `known_shelved`: the search result is already the user's shelved edition, so
  // there's no other edition to look for.
  let (book_id, known_shelved) = if !book_id.is_empty() {
    (book_id, false)
  } else {
    // Before doing an ISBN/search lookup, check if the book is already on the user's
    // currently-reading shelf. If so, link to that edition and let the hook ask the
    // user whether to keep StoryGraph's progress or push Kobo's.
    if let Some((ref title, _)) = meta {
      if let Ok(Some((shelf_id, shelf_progress))) = storygraph::find_on_shelf(title) {
        log!("BEGIN_JSON\n{}", serde_json::json!({
          "resolved_book_id": shelf_id,
          "needs_shelf_confirmation": true,
          "progress_percent": shelf_progress,
        }));
        return Ok(());
      }
    }

    match find_book(&isbns, meta.as_ref()) {
      Some(book) if is_shelved(&book) => (book.book_id, true),
      Some(book) => (storygraph::prefer_digital_edition(&book, kobo_language(content_id.as_deref()).as_deref())?, false),
      None => book_not_found("Couldn't find this book on StoryGraph. Please link it manually."),
    }
  };

  // Push to whichever edition is on the shelf (e.g. an audiobook the user switched to).
  // It's reported as `resolved_book_id`, which the hook saves as the book's link, so
  // the next sync finds it straight away on the shelf page.
  let shelf_id = if known_shelved { book_id.clone() } else { shelved_book_id(&book_id, meta.as_ref())? };
  if shelf_id != book_id {
    log!("Shelved edition is {shelf_id}, not {book_id}: reporting it so the link follows");
  }
  let user_book = match storygraph::update_progress(&shelf_id, "percentage", args.value, title, args.reread) {
    Ok(user_book) => user_book,
    // Finished and no reread requested: tell the hook, which asks the user (or, for an
    // auto-sync, just remembers the status for the prompt shown when the book is opened).
    Err(e) if e.is::<storygraph::BookFinished>() => {
      log!("BEGIN_JSON\n{}", json!({
        "error_code": "BOOK_FINISHED",
        "resolved_book_id": shelf_id,
        "status_id": 3,
      }));
      return Ok(());
    }
    Err(e) => return Err(e),
  };
  let mut resp = serde_json::to_value(&user_book)?;
  resp["resolved_book_id"] = json!(shelf_id);
  log!("BEGIN_JSON\n{}", resp);
  Ok(())
}
