# NickelStorygraph

## About

**Read, track, journal, and review — all from your Kobo.** KOReader is not required.

A Kobo eReader plugin that integrates with [StoryGraph](https://app.thestorygraph.com). Automatically syncs your reading progress for both Kobo store and sideloaded books, logs highlights and notes as journal entries, and lets you view common StoryGraph features directly from your device.

> **Note:** Wi-Fi is required for all StoryGraph features. StoryGraph has no public API, so this plugin uses the StoryGraph website on your behalf, performing the same actions you would, such as updating your progress or writing a review. Some features may stop working if the website changes.

> **Note:** This plugin does not currently support firmware 5.x or the Kobo beta (6.x). See [Installation](#installation) for details.

- [Features](#features)
- [Installation](#installation)
- [Configuration](#configuration)
- [Usage](#usage)
- [Screenshots](#screenshots)
- [Troubleshooting](#troubleshooting)
- [Uninstall](#uninstall)
- [Contributing](#contributing)
- [Acknowledgements](#acknowledgements)
- [License](#license)

## Features

### Syncing & book linking

- **Progress sync** — Updates your StoryGraph reading progress automatically as you read
- **Auto-link** — Finds the matching StoryGraph edition the first time a book syncs
- **Edition management** — Link to any edition, audiobooks included, and follow edition changes you make on the website
- **Book status** — Set Want to Read, Currently Reading, Paused, Read, or Did Not Finish, and start rereads
- **Books only** — Instapaper articles and Kobo store previews never sync

### Journal & reviews

- **Reading journal** — View your StoryGraph journal and add new entries with notes
- **Annotations** — Sync Kobo highlights and notes to your StoryGraph journal, each highlight as its own journal entry
- **Ratings & reviews** — Rate books in quarter stars, write reviews, tag moods, and answer book property questions

### Home screen menu

Accessible from the Kobo home screen without opening a book (works alongside [NickelMenu](https://pgaskin.net/NickelMenu/) and [NickelHardcover](https://codeberg.org/StrayRose/NickelHardcover) if they're also installed):

- **Currently Reading** — Current and paused books with progress, in a tabbed view
- **Community Feed** — Scrollable view of your friends' reading activity, ratings and reviews
- **Reading Goals** — Progress towards your Page / Minutes / Books goals, plus your reading streak

## Installation

> **Firmware 5.x and the Kobo beta (6.x) aren't supported yet.** The newer firmware installs plugins differently, so the steps below won't work on it. If you installed the plugin before upgrading to the beta, it may still work, but you may not be able to update it. I'm planning to add support soon.
>
> To check your version, go to **Settings → Device information** on your Kobo.

1. Download `KoboRoot.tgz` from the [releases page](../../releases).
2. Connect your Kobo to your computer via USB.
3. Copy `KoboRoot.tgz` into the `.kobo/` folder on the device root. The `.kobo` folder may be hidden — on Windows, enable "Show hidden items" in File Explorer; on macOS, press `Cmd+Shift+.` in Finder.
4. Safely eject the Kobo — it will install the plugin automatically on reconnect.
5. Once the Kobo restarts, log in by following [Logging in to StoryGraph](#logging-in-to-storygraph) below. The plugin won't work until you do this.

### Logging in to StoryGraph

StoryGraph has no public API or login screen the plugin can use, so you log in by copying two cookies from your web browser into `config.ini`. You only need to do this once, and again whenever the cookies expire.

> **Keep your cookies private.** Treat them like a password: anyone who has them may be able to get into your StoryGraph account. Never share your `config.ini` or post your cookies when asking for help.

**Step 1: Get your cookies from a computer browser**

1. On a computer, log in to [app.thestorygraph.com](https://app.thestorygraph.com) in Chrome, Edge, or Firefox.
2. Press `F12` to open the developer tools.
3. Open the cookies list:
   - **Chrome / Edge:** **Application** tab → **Storage** → **Cookies** → `https://app.thestorygraph.com`
   - **Firefox:** **Storage** tab → **Cookies** → `https://app.thestorygraph.com`
4. Find these two rows and copy the text in their **Value** column (double-click the value to select it):
   - `_storygraph_session`
   - `remember_user_token`

   If you don't see `remember_user_token`, log out of StoryGraph, then log back in with **Remember me** ticked.

**Step 2: Find `config.ini` on your Kobo**

1. On the Kobo, open any book, tap the StoryGraph icon, and choose **Sync now**. The plugin creates `config.ini` the first time it runs. You'll see a "Please set session_cookie" error; that's expected for now.
2. Connect the Kobo to your computer via USB and open `.adds/NickelStorygraph/`. You need hidden files visible to see `.adds`, the same as for `.kobo` during installation.
3. Open `config.ini` in a plain text editor (Notepad, TextEdit, VS Code). Don't use Word.

> **Windows users:** File Explorer hides file extensions by default, so `config.ini` shows up as just **`config`**. That *is* the right file. Don't create a new file called `config.ini`: Windows will save it as `config.ini.txt` and the plugin will ignore it. To see real file names, turn on **View → Show → File name extensions** in File Explorer.

**Step 3: Fill in your login details**

At the top of `config.ini` you'll see these lines:

```ini
; session_cookie =
; remember_user_token =
; user_slug = yourname
```

The `;` at the start of a line makes the plugin ignore it. For all three lines, **delete the `;` and the space after it** so the line starts with the setting name. Then fill in your own values after the `=`:

```ini
session_cookie = paste-your-_storygraph_session-value-here
remember_user_token = paste-your-remember_user_token-value-here
user_slug = your-storygraph-username
```

- `user_slug` is your StoryGraph username. To find it, open your profile on the StoryGraph website and copy the part of the address after `/profile/`. Replace the example `yourname` with it.
- Paste the values without quotes, and make sure each one stays on a single line.

**Step 4: Save and eject**

Save the file, safely eject the Kobo, and open a book. Tap the StoryGraph icon and choose **Sync now** to check it worked.

**Common mistakes**

| Symptom | Cause |
|---|---|
| "Please set session_cookie" after editing | The line still starts with `;`, or you edited `config_example.ini` or a `config.ini.txt` instead of `config.ini` |
| Two files named `config` and `config.ini` in the folder | The one shown as `config` is the real `config.ini`. Delete the one you created and edit the original |
| Worked before, now says the session has expired | Your cookies expired. Repeat Steps 1 and 3 with fresh values |

## Configuration

You can change these options on the Kobo itself, under **Settings** in the StoryGraph menu. They're saved in `.adds/NickelStorygraph/config.ini`, which you can also edit from a computer. Your login details can only be set in that file.

Always edit `config.ini`, not `config_example.ini`, which is only a template.

### Key options

| Option | Default | Description |
|---|---|---|
| `auto_sync_default` | `false` | Whether auto-sync is enabled for new books by default |
| `sync_on_close` | `always` | When to auto-sync: `always`, `never`, or a percentage threshold (e.g. `5`) |
| `threshold` | `20` | Sync while reading if progress changes by more than this many percentage points |
| `sync_bookmarks` | `always` | When to sync highlights/notes: `always`, `manual` (only on manual sync), `finished` (only on book completion), or `never` |
| `sync_daily` | off | Hour of day to sync even if asleep (1–24, e.g. `2` for 2am) |
| `completion_prompt` | `true` | When you reach the end of a book, ask whether to mark it as read, then offer a review. **Not now** or closing the prompt changes nothing |
| `simple_review` | `false` | Show only the rating and thoughts fields when writing a review |
| `home_menu` | `true` | Show the StoryGraph home screen menu (see below) |
| `home_menu_reading` / `home_menu_feed` / `home_menu_goals` | `true` | Show/hide individual items in the home screen menu |

## Usage

Open any book and tap the StoryGraph icon in the reading toolbar at the top of the screen to access the menu. **Auto-sync is disabled per book by default** — use **Enable auto-sync** from the menu the first time you open a book, or set `auto_sync_default = true` in `config.ini` to enable it automatically for all books.

- **Sync now** — Immediately push your current reading progress
- **Enable / Disable auto-sync** — Toggle automatic syncing for this book
- **Book management**
  - **Manually link book** / **Unlink book** — Search StoryGraph to link this book to a specific edition, or clear the link
  - **Sync edition from web** — Update the linked edition straight away after changing it on the StoryGraph website
- **Update book status** — Set your reading status, and mark the book private or public with **Private: Yes / No**. If you open, sync or turn on auto-sync for a book you've finished, the plugin asks whether to start a reread
- **Open reading journal** — Browse journal entries and add new ones
- **Write a review** — Rate and review the book. You're also offered this when you finish a book
- **Settings** — Change sync behaviour and other options

### Home screen menu

A **StoryGraph** button in the home screen's tab bar (alongside Home/Discover/My Books/etc.) opens a menu with Currently Reading, Community Feed, Reading Goals, and Settings, without needing to open a book first. If you also use NickelMenu, both buttons appear side by side.

Turn this off, or hide individual items, in **Settings**.

If you have a reading streak set up on StoryGraph, your current streak, longest streak and streak requirement show at the bottom of **Reading Goals**.

### How auto-linking works

The first time a book is synced, NickelStorygraph looks up the correct StoryGraph edition automatically:

1. Uses the edition already on your StoryGraph shelves if the book is there, with any status
2. Otherwise extracts ISBNs from the EPUB metadata and searches StoryGraph, ISBN-13 first
3. Falls back to a title + author search if no ISBN match is found
4. Prefers a digital edition in the book's language, rather than a paperback, hardcover or translation
5. Saves the resolved edition so later syncs go straight to it

Every sync, status change, review and journal entry goes to the edition on your shelf. If you change editions on the StoryGraph website, the next sync follows automatically.

If a book can't be found automatically, a prompt appears to link it manually.

## Screenshots

### Home screen menu

| | | |
|---|---|---|
| ![Home screen tab bar menu](screenshots/home-menu.png) | ![Currently Reading](screenshots/currently-reading.png) | ![Currently Reading — Paused tab](screenshots/currently-reading-paused.png) |
| Tab bar menu | Currently Reading | Currently Reading — Paused |
| ![Community Feed](screenshots/community-feed.png) | ![Reading Goals and streak](screenshots/reading-goals.png) | |
| Community Feed | Reading Goals & streak | |

### In-book menu

| | |
|---|---|
| ![In-book reading toolbar menu](screenshots/in-book-menu.png) | ![Update book status](screenshots/book-status.png) |
| Reading toolbar menu | Update book status |

### Book linking

| | |
|---|---|
| ![Manually link book search results](screenshots/search-results.png) | ![Edition selection](screenshots/editions.png) |
| Manually link book | Edition selection |

### Journal & reviews

| | |
|---|---|
| ![Reading journal](screenshots/reading-journal.png) | ![Write a review — rating and thoughts](screenshots/review-ratings.png) |
| Reading journal | Write a review |
| ![Write a review — moods and book properties](screenshots/review-moods.png) | ![Write a review — Simple review mode](screenshots/review-simple.png) |
| Moods & book properties | Simple review mode |

### Settings

| | |
|---|---|
| ![Settings dialog](screenshots/settings.png) | ![Settings — book information and advanced](screenshots/settings-book-info.png) |
| Settings | Book information & advanced |

## Troubleshooting

**First, update to the [latest release](../../releases).** This fixes most problems, including "Cloudflare bot check" errors and books wrongly showing as complete. Your installed version is shown at the top of **Settings**.

If that doesn't help, find your problem below.

### Installing and logging in

| Problem | What to do |
|---|---|
| The StoryGraph icon doesn't appear when you open a book | Check that `.adds/NickelStorygraph/` on your Kobo contains a file named `cli`. If it doesn't, [install the plugin](#installation) again. Firmware 5.x and the Kobo beta (6.x) aren't supported yet. |
| "Please set session_cookie" | Your login details aren't being read. See **Common mistakes** at the end of [Logging in](#logging-in-to-storygraph). |
| "StoryGraph session has expired" | Copy fresh cookies into `config.ini` by repeating Steps 1 and 3 of [Logging in](#logging-in-to-storygraph). |

### Syncing and books

| Problem | What to do |
|---|---|
| "Cloudflare bot check" error on the latest release | StoryGraph may be limiting access temporarily. Try again later; you don't need new cookies. |
| A book can't be found, or links to the wrong edition | Use **Book management → Manually link book** to choose the right edition. |
| A book you just opened shows "Book Complete!" or 100% on the latest release | Convert the book from EPUB to KEPUB, for example with Calibre's KoboTouch driver. |

### Still not working?

StoryGraph may have changed something on its website that the plugin relies on. To report the problem:

1. On the Kobo, go to **Settings → Save system logs**.
2. Connect the Kobo to your computer and copy the log file from `.adds/NickelStorygraph/`.
3. Open a [GitHub issue](../../issues) with the log file and your plugin version. Never include your cookies or `config.ini`.

## Uninstall

1. Connect your Kobo via USB.
2. Create an empty file named `NickelStorygraph_uninstall` in the root of the Kobo's internal storage (the same level as the `KOBOeReader` folder you see when you plug it in).
3. Safely eject the Kobo — the plugin will remove itself on reconnect and the file will be deleted automatically.

Alternatively, delete `.adds/NickelStorygraph/` from the device's internal storage manually and restart the Kobo.

## Contributing

To build the plugin yourself or work on the code, see [CONTRIBUTING.md](CONTRIBUTING.md).

## Acknowledgements

- Thank you to the [StoryGraph](https://app.thestorygraph.com) team for their amazing work on the application. NickelStorygraph is an unofficial plugin and isn't made or endorsed by StoryGraph.
- Forked from [NickelHardcover](https://codeberg.org/StrayRose/NickelHardcover) by Ava Johnson, a Kobo plugin for [Hardcover](https://hardcover.app). Large portions of the hook and CLI infrastructure are derived from that project.
- Uses [NickelHook](https://github.com/pgaskin/NickelHook) by Patrick Gaskin for Kobo plugin injection.
- Coexists with [NickelMenu](https://pgaskin.net/NickelMenu/) by Patrick Gaskin, whose source was read directly to make the two mods share the home screen tab bar correctly (chaining into NickelMenu's own button-injection hook so both buttons appear) and to size our tab bar icon at runtime the same way NickelMenu sizes its own custom menu icons.
- Built using [NickelTC](https://github.com/pgaskin/NickelTC) by Patrick Gaskin, the ARM cross-compilation toolchain for Kobo development.

## License

MIT. See [LICENSE](LICENSE).
