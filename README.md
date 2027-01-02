# LoogriGram Desktop

A personal, privacy-minded build of [Telegram Desktop](https://github.com/telegramdesktop/tdesktop) for Windows. It has no ads, no Premium, no Stars or other paid features, no stories, and no non-essential telemetry, and ghost mode is on by default.

**Not affiliated with Telegram.** LoogriGram is an unofficial third-party client built on the official Telegram Desktop source and the public Telegram API. It talks to Telegram's servers exactly as the official client does, so nothing here hides your activity from Telegram itself.

It's built for one person's daily use and published because the license requires the source. There are no support or feature promises.

## What's different

### Ghost mode (on by default)

One switch in the main menu, next to Night Mode.

- No "typing…" or other activity indicators are sent. Speaking in a group call still shows.
- You always appear offline.
- It sets **Last Seen** to *Nobody* and turns on **hide read time** on the server, once when an account first logs in and again each time you switch ghost mode on. People on your Last Seen "Always share with" list keep seeing it. Turning ghost mode off doesn't change either setting back.

**Read receipts are still sent.** Telegram uses the same request both to tell the sender you've read a message and to sync your read position to your other devices, so blocking it made everything read on the desktop show up unread on the phone. Hiding the read *time* is the part that can be had without breaking sync.

### Removed

- **Ads.** No sponsored messages in channels, in the media viewer, or in search results.
- **Telemetry that isn't needed to use Telegram.** Per-message reading time and scroll depth, view-count reporting from channels, and calls' diagnostics: a finished call's debug statistics are never sent to Telegram. Rating a call (stars and a comment) is still yours to give.
- **Everything to do with money, in either direction.** Premium subscriptions and upsells, Stars, TON, gifts, giveaways, paid media, paid posts, paid reactions, paid messages, boosts, Telegram Business and channel earnings. Messages that carry a gift, a giveaway, a payment or a price are hidden rather than shown. Chats with people who charge per message are locked, with a note explaining why. TON links aren't opened either: neither `ton://` payment links nor TON Sites (`tonsite://` and `.ton` addresses), from a chat or from a Mini App. Anything left that would lead to one of these - a link to a boost, an invoice, a gift code, Stars or a TON address (TON Connect included), a bot's or Mini App's request to pay or to set an emoji status, a Premium-only emoji, sticker or tap - says "LoogriGram doesn't support Telegram's paid features." instead of doing nothing. A number whose login code Telegram only sends for a fee says so.
- **Premium is shown for nobody.** Everyone looks the same: no Premium badges or emoji statuses on anyone, and no Premium-only tools in the interface. Limits that Telegram's servers enforce on free accounts still apply.
- **Stories**, entirely: the strip, profile rings and tabs, the viewer, statistics and data export. Messages that carry a story are hidden. Replies to a story keep their text.
- **AI compose**, **AI summaries** of long messages (the button beside them that swapped the text for a summary), **large animated emoji**, the **greeting sticker** in empty chats, and **emoji and sticker suggestion popups** above the message field.
- **Trending stickers and emoji.** Telegram's suggested packs don't appear anywhere: no Trending tab, no trending packs in the sticker or emoji panel, and no counter for packs you haven't looked at. Your own packs, sticker search and packs opened from a link work as before.
- **Big animations over the chat.** No burst when a reaction is added or arrives, and no message effects: none are offered when sending, and those on messages you receive are neither played nor shown. No Premium sticker effects, whether the sticker is sent, tapped or held to preview it, and Premium stickers appear as drawn rather than flipped toward the chat. No emoji interactions (tapping a big emoji, or the "watching" note when someone taps yours), and no birthday balloons on profiles. Right-clicking a reaction shows only who reacted. Reactions, stickers and emoji themselves work as before.
- **Swipe to the next unread channel.** Scrolling past the end of a channel or topic with a touchpad or touchscreen no longer jumps to the next unread one, and its setting is gone.
- **Bots can't set your emoji status.** The permission is revoked if a bot already had it. An account verified by a bot rather than by Telegram looks unverified.
- **Nags and Telegram's help:** the quick-reaction strip on hover (reactions are still on right-click), the FAQ / Features / Ask a Question rows and the links that opened them, the "is this still your number?" prompt, and the "Add your birthday" and "Add your photo" bars above the chat list. The two-step verification password reminder is kept, because forgetting that password locks you out.
- **Google Maps and Mapbox.** The map for picking a place is drawn from OpenStreetMap instead (see Added). A location someone sends you opens in your default maps app, or on openstreetmap.org in your browser when you have none, not in Google Maps.
- **Contacts.** No Add Contact, no contact list, and no "My Contacts" option in privacy settings, chat folders or reaction notifications. Wherever you pick people, such as for a new group, a call or a privacy exception, the app offers the people you have private chats with, most recent first, with search. Contact cards you receive still show their details and a Message button, but can't be saved or sent on. If your account already holds contacts, Privacy and Security has a Delete All Contacts button. A privacy setting saved earlier as My Contacts shows as Nobody, and stays as it was until you change it. Exporting your Telegram data no longer offers a contacts list.
- **Special treatment of people writing to you for the first time.** With contacts gone everyone is new, so there is no bar offering to block or report them, no card about them (their phone number's country, sign-up date, groups in common, recent name or photo changes), and their links and link previews aren't held back until you answer.
- **Content protection.** Copying, saving and screenshots work on everything, including chats whose owners restrict saving, and view-once or self-destructing media. Forwarding protected messages still isn't possible: Telegram's servers refuse it.
- **Links to what's gone.** A link that would open something removed above with nothing left to show, such as an AI compose style, the contact list or Telegram's FAQ, says "LoogriGram can't open this link." A link to a removed setting opens the settings page it was on, and a story link opens the chat of whoever posted it. Links to paid features say so instead (see above).
- **Telegram's updater and crash-report uploads.** Updates come from this repository instead (see below).
- **macOS and Linux builds.** This tree builds for Windows only.

### Changed defaults

- **Your location is used only when you ask for it.** The app asks Windows where you are only right after you click something that needs it: the map's locate button, a bot's location button, an inline bot that wants it for its results, or a Mini App that asks. Windows 10 has no prompt of its own for this, so LoogriGram does the asking: clicking the map's locate button is your answer, and a bot, a Mini App or a web page inside one gets a question every time - an inline bot at the start of every search with it, the answer lasting only for that search. The location is read once and nothing remembers it.
- **The window is drawn on the GPU**, through Direct3D 11 and Qt 6, as in Telegram's own app since 7.3.2. Experimental settings has "Use Qt RHI renderer" to switch back to drawing on the CPU. Text is drawn by Windows' DirectWrite, so it looks slightly different from earlier builds, and deleting messages plays a short "disintegrate" animation, as on Android.
- Media auto-download: photos and GIFs only.
- Muted chats don't count toward the unread badge (folder counters still include them).
- Notifications for pinned messages are off.
- Archive and Mute for new chats is switched off once on each account, as with no contacts it would take every new chat. Turn it back on in Privacy and Security, under New chats, if you want it.

### Added

- A chat's own menu (⋮ at its top right) can add the chat to a folder and archive or unarchive it, as right-clicking it in the chat list can. This works for private chats, groups and channels alike, and in a group with topics the menu of its topic list (or of a topic, when the group shows topics as tabs) files the whole group.
- Holding the mouse button on a sticker in a chat shows it enlarged, as holding one in the sticker panel does, until you let go. Clicking it still opens its pack, and right-clicking still opens the message menu.
- Pinned messages show as a small pill at the top right of a chat (a pin and how many messages are pinned) instead of a bar with the message text across the top. Clicking it jumps to each pinned message in turn, newest first. Right-clicking it can hide it until something new is pinned, or open the list of all pinned messages. The chat's own menu (⋮) has "Pinned messages" too, so the list stays reachable after the pill is hidden.
- The emoji, sticker and GIF button sits at the left of the message field, just before the attach button (the paperclip), as on Android, and its panel opens above it. In Telegram it's at the right, beside the send button. It also stays there while a bot's keyboard is open, when Telegram swaps it for the button that hides the keyboard.
- Requests to join show outside the chat. A group or channel where you can approve them gets a green badge in the chat list, a person with a plus, while anyone is waiting (grey if the chat is muted), and each new request brings a notification ("Alice requested to join", or how many are waiting), even from a muted chat. Clicking it opens the chat, whose bar at the top lists the requests. Telegram shows them only in that bar, so you see them only when you happen to open the chat.
- **A map to pick a place on**, drawn from OpenStreetMap: the attach menu's Location item sends any place, and a poll answer can carry one, replaced from its preview. Move the map under the pin, or search for places around it. A search runs only when you start one, through Telegram's venue bot, which then sees the area you searched; the app never looks up places around you by itself, and it shows a point's coordinates rather than sending it anywhere to be named. Map tiles come straight from openstreetmap.org, not through your proxy, asked for as LoogriGram, as OpenStreetMap asks of apps.
- **Videos that were cut off while being sent still play.** Telegram for Android sometimes sends a video before it has finished converting it. Such a file lacks the part that tells a player how to read it, so no app opens it, Telegram included. LoogriGram works that part out and plays what arrived, picture and sound. What was never uploaded can't be brought back, so the video can be shorter than its message says. It works with the way phones normally encode video; a few unusual ones still won't open.

### Fixed

- Pressing Enter or Space on a focused button acts once. With the pointer also over the button, it acted twice.
- Scrolling a chat full of animated stickers, emoji or GIFs no longer makes animations briefly less smooth.
- Transferring a channel or group to someone when you're over the communities limit shows that limit, instead of a "server error".

### Kept on purpose

- Read receipts (see above).
- Delivery confirmations for login codes sent through Telegram Gateway. Without them, services tend to resend the code by SMS.
- Verified, scam and fake badges. They're warnings, not purchases.
- The proxy sponsor channel label, because it discloses who runs the proxy.

### Security

Security fixes from newer Telegram releases are carried over without the rest of those releases. Most change nothing you'd notice. These do:

- Links to files on your computer, and links of kinds the app doesn't open, are refused with "LoogriGram can't open this link." instead of being handed to Windows.
- A link whose text doesn't show where it leads asks before opening in more places: in Shared Links, in Instant View when the page falls back to the browser, and where its text is drawn as a date or an emoji.
- A notification's reply box closes when the app locks with your passcode, and replies are refused until you unlock.
- A link with an unusual scheme (`mailto:`, `tel:` and the like) asks before opening, and so does a link in rich text whose address mixes alphabets.
- When your proxy turns out to be misconfigured, the app asks whether to disable it instead of disabling it.
- A bot asking you to pick several chats lists every admin right it would get there before anything is sent.
- An image larger than 4096 pixels on a side opens in the viewer scaled down to 4096, so zooming in shows less detail than the file has.
- An SVG file sent in a chat shows as a plain file, with no preview picture, so its content isn't read until you open it. So does an image in a rare format (PPM, PGM, PBM, XBM or XPM): pictures are decoded only from the common formats.
- Pictures and files that a bot or a Mini App points to (inline results and their previews, Mini App downloads) load only from the internet: an address on your own computer or local network is refused, even when a redirect leads there.
- A Mini App gets permission to message you only when you allow it in the box it opens with. It used to get it when added to the menu, or when a verified bot skipped the box.
- A file from a verified group, bot or person gets the usual "this file could harm your computer" warning; only verified channels skip it. A file whose extension contains a space, which Windows treats as having none, opens through "Open with".
- Video and audio are decoded by FFmpeg 8.1.4, the version the Android app uses, with 51 security fixes that no FFmpeg release has yet, the same set as the Android app's. One more audio format plays: xHE-AAC. IAMF, a newer immersive-audio format in MP4 files, is left out, as before.
- Web pages in Mini Apps, Instant View and embeds can't download files on their own; a Mini App's own download button, which asks first, still works. Camera and microphone are asked in LoogriGram's own box every time and never remembered, like location; anything else a page asks for (notifications, sensors, file access and the like) is refused. Answers that earlier versions saved are forgotten.
- A Mini App's alert, confirmation or prompt closes when the app locks with your passcode, instead of staying usable above the lock.
- Nothing opens above the passcode lock. A window or notice that arrives while the app is locked, such as the result of something you started before locking, is closed at once, as locking closes those already open. The terms of service, the explanation of a forced logout and Telegram's own popups wait until you unlock; the lock screen's own Log out still asks first.
- The placeholder windows shown while separate chat windows reopen at startup are titled "LoogriGram" while the app is locked, and with a passcode set, chat names aren't saved for them at all. Those of an account that logs out close.
- In a group, a reply meant privately for a bot (to its private message, or with one of its private commands) is never posted to the whole group if the bot's message disappears first: it isn't sent, or Send is refused. That includes an album still uploading.
- A bot start link (`t.me/somebot?start=…`) clicked anywhere but the bot's own chat opens the chat with its Start button instead of starting the bot for you.
- A trimmed video's cover, the picture others see before playing, is always a frame you kept.
- With "Use proxy for calls" on, a call no longer connects straight to the other person, who could then see your IP address; it goes through your proxy to Telegram's relays.
- With peer-to-peer calls off, the other side of a call can no longer make your computer look up an address of its choosing.
- A malformed video frame in a call no longer crashes the app.
- A link to a look-alike address under a non-Latin ending (`.рф` and the like) asks before opening and shows the address encoded, as Latin ones already did.

## Installing and updating

1. Download `LoogriGram.exe.gz` from the [latest release](https://github.com/romanimpair-jpg/LoogriGram-Desktop/releases/latest) and unpack it (7-Zip or any gzip tool).
2. Put `LoogriGram.exe` in a folder of its own and run it.

It needs 64-bit Windows 10, version 1809 or later.

Your session and settings are stored in a `tdata` folder next to the executable, so **always run it from the same folder**. A copy started from somewhere else starts a fresh, logged-out profile. To update by hand, replace only the `.exe`.

The app checks this repository's releases when it starts and then every hour while it runs, and offers new builds from the main menu. The check is an anonymous request to GitHub and carries nothing about your account. Like pictures that bots point to, it goes through your proxy when that's a SOCKS5 or HTTP proxy; an MTProto proxy can't carry it, so with one it goes directly from your own connection. Releases are verified only by GitHub's HTTPS, not by a signature. Every "Update" button in the app, such as one on a message this version can't show, checks LoogriGram's own releases instead of sending you to Telegram's download page.

Each time it starts, LoogriGram makes itself the app for `tg://` links, which t.me web pages use to open a chat in the app. If you also have another Telegram app, Windows lists both in its Default apps settings under the TG link type, and whichever you pick there keeps those links.

## Building

Builds run on GitHub Actions and are started by hand. See [`.github/workflows/win.yml`](.github/workflows/win.yml). The fork's work lives on the `patches` branch, and `dev` holds the upstream baseline it was forked from. [`LOOGRIGRAM.md`](LOOGRIGRAM.md) on `patches` holds the maintainer notes: build details, pitfalls, and the reasons behind each change.

Every change from upstream in the source carries a `LoogriGram:` comment, so

```
grep -rn "LoogriGram:" Telegram/SourceFiles
```

lists the complete behavioural difference from Telegram Desktop.

## License

GPLv3 with the OpenSSL exception, the same as Telegram Desktop. See [LICENSE](LICENSE) and [LEGAL](LEGAL).
