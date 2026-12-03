use anyhow::Result;
use argh::FromArgs;
use serde_json::json;

use crate::log;
use crate::storygraph;
use crate::utils::{VERSION, resolve_book_id};

/// Create a journal entry (note or highlight) on StoryGraph.
#[derive(FromArgs, PartialEq, Debug)]
#[argh(subcommand, name = "insert-journal")]
pub struct InsertJournal {
  /// storygraph book slug
  #[argh(option)]
  pub linked_id: Option<String>,

  /// kobo content ID
  #[argh(option)]
  pub content_id: Option<String>,

  /// journal entry body text
  #[argh(option)]
  pub text: String,

  /// reading progress percentage at time of entry (0–100)
  #[argh(option, default = "0")]
  pub percentage: u32,

  /// privacy level — ignored (StoryGraph does not expose per-entry privacy via the web API)
  #[argh(option, default = "String::new()")]
  pub privacy: String,
}

pub fn run(args: InsertJournal) -> Result<()> {
  log!("{} {:?}", &*VERSION, args);

  let book_id = resolve_book_id(args.linked_id, args.content_id.as_deref())?;

  storygraph::insert_journal(&book_id, &args.text, args.percentage, "percentage")?;
  log!("BEGIN_JSON\n{}", json!({ "success": true }));
  Ok(())
}
