use anyhow::Result;
use argh::FromArgs;

use crate::log;
use crate::storygraph;
use crate::utils::{VERSION, kobo_title, resolve_book_id};

/// Get the current user's reading status for a book.
#[derive(FromArgs, PartialEq, Debug)]
#[argh(subcommand, name = "get-user-book")]
pub struct GetUserBook {
  /// storygraph book slug (stored in Kobo settings after linking)
  #[argh(option)]
  pub linked_id: Option<String>,

  /// kobo content ID (used to look up ISBN if not linked)
  #[argh(option)]
  pub content_id: Option<String>,
}

pub fn run(args: GetUserBook) -> Result<()> {
  log!("{} {:?}", &*VERSION, args);

  let book_id = resolve_book_id(args.linked_id, args.content_id.as_deref())?;

  let title = kobo_title(args.content_id.as_deref()).map(|(title, _)| title);
  let user_book = storygraph::get_user_book(&book_id, title.as_deref())?;
  log!("BEGIN_JSON\n{}", serde_json::to_string(&user_book)?);
  Ok(())
}
