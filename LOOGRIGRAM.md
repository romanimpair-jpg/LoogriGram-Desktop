# LoogriGram Desktop — maintainer notes

Personal fork of Telegram Desktop for Windows, started 2026-09-07. No ads, no
non-essential telemetry, no money features in either direction, no Premium, no
stories, our own updater, and a ghost mode that is on by default.
`README.md` is the public summary; this file is for whoever works on the tree
next.

Upstream's `AGENTS.md` is still canonical for code style. Where it and this
file disagree, this file wins on anything fork-specific.

---

## Status (2026-09-20)

**Finished and conserved.** Every planned removal is done, the tree builds
green, and the release then was `g7b24c5a` (run `35459450326`).
Work has moved to Android; see `loogrigram-android/LOOGRIGRAM.md`.

| | |
|---|---|
| Diff against `dev` | 2,150 files, +7,913 / −279,303 lines |
| Behavioural diff | 481 `LoogriGram:` comments; `grep -rn "LoogriGram:"` lists them |
| Platforms | Windows x64 only; macOS and Linux code deleted |
| Qt | **Qt 6.12.1 since 2026-12-16, attempt 1 - passed the white-flash test on the user's PC, released as `g515799d` (2026-12-17)** - the official client's since 7.3.2; Qt 5.15.19 before, while the official client shipped it (see "Qt 5, not Qt 6" - this matters). Upstream's RHI renderer recovery (`db28630f6e`) and the Thanos effect's two fixes (`f0aa39cb1c`, `34a86ed1a5`) ported 2026-12-23, released in `g8a24b57` (2026-12-24) |
| Updates | Ours, from this repository's releases |

Open items are in "Open and known" below. None of them block anything.

**Contacts removed 2026-12-07**, on both clients (see "Removed"): desktop
`8870cfd66a..144d2ac2ee`, "No contacts, step 1" to "step 8", plus a
missing include (`d49ecac6ce`). Released as `gd49ecac` (full build
47849634718, green); the two runs before it failed on stale precompiled
headers (see "The build store") and on that include.

**Location on request, 2026-12-14**, both clients (see "Removed": "Mapbox
and Google Maps; location only on request"): `0d0914c99a` (the picker back
on OpenStreetMap, located only on a click), `6a25546cfe` (received
locations to openstreetmap.org instead of Google), `fad13d663b` (bots,
Mini Apps and their pages ask every time; `lib_webview` from our fork).
Released as `g6820adc` (full build 49379836999, green, 2026-12-14), with
everything unbuilt since `g3a27db1`: the web-file check, text recognition
deleted, hardening part 11, self-destructing documents saving. The run
before it, 49241936469, failed on one object: the poll box's restored point
built `Data::LocationPoint` directly, whose constructor the hardening's
`d45cb7105d` had made private since (`6820adc491` goes through
`FromCoordinates`).

**FFmpeg n8.1.4, 2026-12-16** (`7e5d9e16da`; "Frozen dependencies" has
the details): released as `gf18a435` (full build 49787919155, green, first
try), with the patches, ffmpeg and tg_owt stages rebuilt. Android's
`g493b0522` carries the same FFmpeg patch set.

**Qt 6.12.1, attempt 1, 2026-12-16** (the user's plan: "try migrating to
qt 6 on our machine with fixes from upstream. if that doesn't work, we try
something else to get rid of white flash. if that doesn't work either, we
just roll back to qt5 and mark the transition as 'not feasable yet'"):
released as `g515799d` (full build 50121147985, green, 2026-12-17, head
`515799d13d`). `d20a8fdb06` (lib_ui fork picks - see "Our library forks"; it
also carries the six premium shaders' deletion, staged before it by
mistake and described in `461159a703`), `461159a703` (Qt warnings in
log.txt), `d1f4a6ce89` (Qt 6.12.1, Qt 5 and tg_angle gone), notes and
README after; `f1f350e9e2` links Mscms, Comctl32 and uiautomationcore
(test build 50010000296 died linking the codegen tools on Mscms). Test
build 50014400295 (dry run) green on its first compile of our Qt 6 code,
and **no white flash** in the user's test (2026-12-17). The test and the
fallback ladder are in "Qt 5, not Qt 6". Upstream's RHI renderer recovery
(`db28630f6e`), owed since the pass, followed on 2026-12-23 (`45c4efff2b`,
released in `g8a24b57` - the user takes that build as its test, so long
as nothing obviously breaks in photos and videos); what it left out is in
"Qt 5, not Qt 6". The same day: the two Thanos fixes the
port showed were missing (`23a6710c50`), the group call viewport's
dead borrowed and VideoStream modes, deleted (`63016cad0e`), three
leftovers of the same host after them: the video stream registry and
the group call messages panel's VideoStream mode (`0ae9649cfd`), and
lib_ui's split RHI virtuals (`94980cb7df`, lib_ui `90ac6d99`); and then
the rest of that live video stream, to the end of its chain: the
compose controls' stream support (`4fb98f029c`, lib_ui `25dbe89d`), the
`VideoStream` group call origin (`2da0c3b0d0`), lib_ui's
`CustomEmojiTextBadge` (`5d044fb8ba`, lib_ui `63f691b6`) and a stale
style include (`39e58b3155`), and after it the story viewer's like
button beside the field (`5c2e4c5a9b`, 2026-12-24) - see "Removed":
Stories. All of it, with the leftover sweep, released as **`g8a24b57`**
(full build 51560104303, green on its first try, 2026-12-24).

**Reopened 2026-10-03 for parity work.** The user made desktop-Android parity
two-way (see "Settled rules"). Done since: **free suggested posts restored**,
both directions, matching Android - `12f173a996` (a free suggestion shows with
Decline | Accept, and Suggest Changes limited to the time) and `f7bbe51779`
(suggesting a post to a channel with a publishing time and no price). A
suggestion with a price stays hidden, and so does a message edited into
having one; the free forwarding request keeps its buttons
(`api_suggest_post.cpp`, renamed back from `api_no_forwards_request`); no
on-disk format changed (a suggestion persists only through the cloud draft).
Its first build, run 37138072076, failed before compiling anything of ours:
every dependency cache had been evicted after the idle fortnight, and the
rebuild died in MSYS2 ("target not found: mingw-w64-x86_64-diffutils").
Upstream's ucrt64 switch was tried and reverted (`6b3c48e7d1`,
`d4958b8bab`) - the rule is to stop following upstream until something
breaks, and then to freeze, not to adopt. The dependencies are now frozen
(`dd0ea5658d`, see Building, "Frozen dependencies"), and the build was
re-run as 37158363951: it rebuilt every library, compiled and linked green,
and then **failed to publish** (HTTP 403 creating the release's tag - CI
lesson 11), so there is no `gdd0ea56` release. Every other
dependency was frozen on 2026-10-04 (`eb81ed044d`). The reverse parity audit
- Android's 337 commits against this tree - ran the same day and found four
gaps, all mirrored here the same day: Telegram's help links, a verifier
bot's note, the updater's hourly re-check, and picking or finding a
location (see "Removed" and "Our own updater"). Those four and the
trending, setup-hint, branding and big-animation removals that followed
shipped together as **`g172a044`** (full build 37320472258, green,
2026-10-05), the first release since `g7b24c5a`. The app takes it through its
own updater.

**`g1358711`** (full build 38633424639, green, 2026-10-14) shipped Add to
folder and Archive in a chat's own menu (`6c0b050615`; see "Added"). It
rebuilt every library, because the Actions caches had been evicted after
nine idle days and the `deps-trees` fallback had never been made (see
"Frozen dependencies"). The same pair for groups with topics
(`26e03b740a`) shipped as **`gf48e0c3`** (full build 38869428265, green,
2026-10-16) after two builds failed in the link - not the code: see CI
lesson 13.

**The build store** (2026-10-17/18, the user's call that builds must not
depend on GitHub's cache expiry): every cache the build uses is now ours -
see "The build store" below. Build #1 filled it and published **`g945a98d`**
(full build 39026350165; CI changes only, the app is `gf48e0c3`'s). The
dry-run rehearsal 39079215620 restored everything and built in 23 minutes:
31 of 32 library stages skipped, one object recompiled. The next real
build uploads `libraries-Release` once more, its fingerprint predating the
symlink rule (`cf655c900c`); after that only what changes uploads.

**`g6758e08`** (full build 41992967191, green, 2026-11-05) shipped the
paid-reaction handling (`3669f1693f`, `4b9d78c77a`), **`g9698c59`**
(full build 42844926244, green, 2026-11-10) the sticker hold preview
(`d03468a7ca`), **`gd3222a6`** (full build 42995557132, green,
2026-11-11) the pinned messages pill (`356cced1ab`, `d3222a60d4`; see
"Added"), **`gb87ee1f`** (full build 43043669755, green, 2026-11-11)
the AI summaries' removal (`7a7e00adcb`; see "Removed"), and
**`g5cabec5`** (full build 43763147483, green, 2026-11-16) the join
requests' badge and notification (`698099a4e9`; see "Added"). The
contacts removal followed as `gd49ecac` (above).

**`gdf391a1`** (full build 47877536151, green, 2026-12-07) shipped tg://
links registered under our own names, on every launch (`4666eabcc8`;
see "Branding"); read back from the registry after the update, `tg` and
`loogrigram.tg` open `app\LoogriGram.exe`. It was the Latest release until
`g8b88960`, below.

**Security fixes, 2026-12-09**, released as **`g8b88960`** (full build
48183908086, green, 2h55m: it rebuilt the updated libraries and Qt 5). It
was the Latest release until `g42a8360`, below. A CVE audit of both clients against upstream; the
user asked for "all of the reasonably painless" fixes.
- `0995cc52e4` ports upstream 7.2.9's fix for **CVE-2026-107181**: a tg://
  link with a `;` in it injected records into the single-instance socket,
  and an `interpret:` record made the app upload a local file - the tdata
  keys, say - without asking. It reached us because tg:// is ours since
  `gdf391a1`. The interpret helper and `build/updates.py` are deleted.
- `d536700dd5` updates libraries (see "Frozen dependencies"): OpenSSL
  3.5.10, FFmpeg n6.1.7, libheif 1.23.7, libde265 1.1.3, lcms2 2.20,
  libjxl's brotli 1.2.1, and the libvpx and Qt 5 security patches from
  later desktop-app/patches revisions. Its first build rebuilds those
  stages, Qt 5 included.
- `b62ff323e8` moves rlottie to desktop-app's `upstream-fixes` branch,
  nine fixes; one matches ZDI-26-757 (CVE-2026-111105). The same day's
  "Add some hardening." on the `tdesktop` branch conflicts with them in
  three files and is not taken: merging them needs a repository to host
  the result, or upstream's move to tlottie.

**WebRTC security fixes, 2026-12-09**, released as **`g42a8360`** (full
build 48269561289, green); one batch with
Android's (parity; see "Settled rules" for the rule behind both):
`3c6ba7ff72` moves tg_owt to `a9d098a`, upstream's last commit before its
WebRTC M159 jump - 18 security and trust fixes on the same WebRTC, the pin
upstream itself shipped before M159. Android's copy got the same fixes by
hand (`7e99f624c`).

**Upstream hardening, part 1, released as `gf59e525`** (full build
48322767559, green; `953af9605b`;
full build 48278697515 failed on `Data::ValidGeoCoordinates`, which
`0257b6f695` calls and upstream added in `2f2b4307fe` - the helper alone is
in `f59e525cf1`): the 19 of
upstream's fixes without CVE numbers that change nothing users see and
applied to our tree as they were - 16 found by Anthropic's OSS Scanner -
each marked with a `LoogriGram:` line naming its upstream commit.
**Part 2, in the same build** (`1a5def6828`): five that conflicted, ported by
hand - service message updates (`d8646f3c81`), inline media frame sizes
(`f7351f7e7e`) and the FrameGenerator chain behind video stickers
(`4701791ae6`, `0c3edbd7f1`, `005d704b02`; upstream's performance refactor
`fd5751c7ca` and the `28b5eb189c` built on it are not taken). Not
applicable here: `fa38a568e7` (web-auth token code we don't have),
`5be601e2ab` (birthday suggestions are hidden content), `26d1e70e2d`
(stories are deleted), `0cbf790866` (its bug came in upstream after our
base), `ed9579460e` (POSIX only), and four TON wallet ones (`616c3c388f`,
`a9dd0046a5`, `f308fcc998`, `902149b86e`). Deferred at first, each on
newer upstream code, then ported by hand as part 10 (`dc9f0246df`):
`b9ea621e19` (CDN parts bound; upstream's `readyToLoadPart` is added here
as a wrapper over our `readyToRequest`) and `261b57a8d1` (media viewer
image bounds; visible in one case, the user's choice - an image file over
4096 px opens downscaled to 4096; its text recognition half is not taken,
recognition never running on Windows). Our own updater read the release information and
the download whole, the 512 MB cap applying only while unpacking; since
`49a4b20373` (released in `gf59e525`) they stop at 1 MB and 512 MB (Android's:
`cd0a48bce`). The
`lib_ui` fixes came with our fork of it (`d31b1b2dd0`), and the visible
ones as part 3, below.

Android's tgnet took the two MTProto reply checks that apply to it, and
upstream Android's own tgnet security fixes from 13.0.0 to 13.4.4
(Android `6a6199b75`). Those have no counterpart owed here: this client
keeps answers per session, takes a 303 only for a main-datacenter request,
and reads handshake replies as their exact types. The other way, Android
needed nothing for the service-message check (`d8646f3c81`): an edit there
builds a new message object, typed by the message it carries.

**Upstream hardening, part 3, released as `ga95453d`** (full build
48389715382, green; `b75d880bff`): the visible
fixes the user chose on 2026-12-09 - all ten offered but `40a6dbfccb`,
whose content check runs only on Linux. Cherry-picked: `c3b0b02b68`,
`e15f36a932`, `c67d345ae2`, `a96ec747d1`, `eaab67ee31`; ported by hand:
`a04bb4d660`, `ee4fbc8f05`, `6bf2ed974b`, `83196be6ec` (the commit says
how). Their `lib_ui` halves came with our fork (`3f6546b`, upstream's
`1f7f5444e2`, for `a04bb4d660`; `7c95cec`, its `487fe9c`, for
`6bf2ed974b`, whose two helpers left the app then), and `52e7023776`, the
unusual-scheme confirmation that `a04bb4d660`'s `ui_integration` half
refines, came as part 8. The README has had a Security section since
(`dev` and `patches`). Android's counterparts: `c39be4ab7`.

**The audit of the other scanner-found fixes** (2026-12-10). Upstream's
`dev` has 109 commits crediting the OSS Scanner; 68 were covered nowhere
here, and every one is now accounted for:
- Taken, all invisible (56): hardening part 4 (`439cb8b9e2`, forty
  cherry-picked), part 5 (`f547f69f1c`: a file saved from memory gets
  Windows' downloaded mark, upstream's update checker is bounded, document
  names lose every bidi control), part 6 (`d45cb7105d`, nine ported by
  hand, the coordinates fix `2f2b4307fe` among them), part 7 (`4d4fb7279b`:
  desktop-app's qtsvg_5.15.19 dash bound, which makes the next build
  rebuild Qt, and two `lib_ui` fixes in our fork), and `lib_base`'s bidi fix
  in its fork. Waiting for the next full build (below).
- Not applicable (8): `827457d51d`, `7b8f55e7db`, `2ac1efdf69` (emoji
  interactions, paid media and stories are deleted), `98b4476dcc` (its
  Windows check is a stub; the fix is Linux's), `8d2f3a37b6` (Linux),
  `63a1831728` (scanner tooling), `c0f9482030` (SVG filters, Qt 6 only),
  `3acb64cf48` (Windows already warned before WPL playlists).
- Visible, decided by the user (4): `52e7023776` (unusual URL schemes ask),
  `2e45b90b51` (a homograph warning for rich links) and `3b8baf09ba` (the
  bad-proxy notice asks instead of disabling) are taken as hardening part 8
  (`e92c818310`); `c6eff0c525` (a click before a Mini App's `ton://` link)
  is overtaken by refusing TON links outright (`72640a4423`): no `ton://` or
  `tonsite://` link opens, TON Sites (the in-app TonSite window, its
  `.magic.org` proxy hosts and webview storage) are deleted, the settings
  slot of its storage token is read past and written empty, and `tonsite://`
  is unregistered from Windows - before `tg://` is registered, since
  unregistering drops the shared `Software\LoogriGram` key. The refusal's
  toast was `lng_open_link_unsupported` ("LoogriGram can't open this link.",
  kept compiled, `9f6519f70c`); since `23c6f81a42` (2026-12-22) a TON link
  says "LoogriGram doesn't support Telegram's paid features." instead, and
  that toast is left to the other refused links (local files, unknown
  schemes).
Android's counterparts: every bidi control out of file names (`1d1a9feb1`),
unusual schemes asking and the proxy notice asking (`c4611acbe`), and TON
links refused (`3b2476f69`), released in `g84f1c4b3` (full build
48427979123, green, 2026-12-10); the rest mend desktop-only code. Parts
4-10, the TON removal, the URL login fix and everything after it on
2026-12-10/11 (`8548a783be`..`538021b81d`) are released in `g3a27db1`
(full build 48895934424, green, 2026-12-12); Android's halves of all of
them in `gf0bae647` (full build 48873666533, green, 2026-12-12). The
second try, 48873661132 (2026-12-12), failed on three `return session().frozen();` from the
content protection removal - `FreezeInfo`'s bool conversion is explicit
- fixed in `8f7e522cd1`; with `-k 0` everything else compiled and the
link was checked by script. The first try,
48427973535 (2026-12-10), failed in `url_auth_box.cpp`: part 4's port of
`d17b03bdc2` read upstream's `state->lost`, a flag its wallet login
rework (`bd1f4a1b45`) added, and `c277274cb1` drops it. With `-k 0`
every other object compiled, and the rebuilt Qt was saved to the build
store, so the next try compiles the app and, since part 9, ANGLE's stage.

**After the audit** (upstream `dev` to `8f36519379`, 2026-12-10, 49
commits): no new scanner-credited fixes. Taken as part 9 (`2f2711d480`),
all invisible: `lib_ui` `e0bd1181` (our `96e5b0e8`; pasted HTML decodes
only plain named entities; tdesktop `a4e8713318`), `05c9a8238b` (save
dialogs survive a session end or window close), `ae4256619f` by hand (a
topic deleted while a saved window waits to restore), and ANGLE
`48bc60bdb1` -> `efb528a712`, nine fix-only commits (`6954bc3afe`'s three
among them; only its own stage rebuilds). With them, the URL login
prompt's lost account (`8af963bdfb`; the lost-account half of
`bd1f4a1b45`, without its wallet; Android `2242a862d`). Visible, taken on
the user's word (`a1eb7795ae`): `393e9b0dc8` stops drawing SVG previews
in chats, so a received SVG is no longer parsed by Qt 5.15 unasked. Upstream gave no
reason; its history does - SVG parsing of received files drew about ten
security fixes from 2026-10-19 on (pattern and mask nesting, filter
memory, dashed strokes, stylesheet reference work, xml:id counting, icon
validation, every received SVG routed through the sanitizer), and the
previews went the day a Bezier recursion through SVG markers was found.
Its companion, `lib_ui` `06219663` (2026-12-10: the sanitizer rejects
markers, text and reapplied pattern paints), came with it as our `b3d0cee5`.
Not ours: `0daf093773` (a Qt 6.12 patch; its route through SVG
markers needs Qt 6.7's marker support), `15914dc8ec` (Qt 6's D3D11),
`e72f8612f8` (no DRED here), LZ4 1.11 (argument checks, no CVE), and the
Linux and wallet ones.

**Hardening part 11** (2026-12-12/13, upstream `dev` `8f36519379`..
`2ace1e8945`, 62 commits, read one by one - a title search had missed
them). Invisible, `b6faea7a7d`: no time sync or special config around a
SOCKS5/HTTP proxy (`f89fba6b91`), Mini App write access only when the
user allows it (`54e2912f1d`), album layouts without empty parts
(`9b47cc5013`, two of three hunks), streaming use-after-destroy
(`8ad4324cf4`, `c1d5bd081e`), a conference-invite null dereference
(`4cc0814d9c`), an export crash (`57934e1f0f`). `130040aef5`: images
decode only from an allowlist (`231aa9f527`, lib_ui `ccbec5c6` = our
`1c386fdf`) - PPM, PGM, PBM, XBM and XPM files now show as files.
`ca7ed833cd`: libvpx's VP8 decoder fixes 0014-0017 and FFmpeg's H.264
overlapping-slice fix, overlaid from patches `76c76d4` (the patches,
libvpx and ffmpeg stages rebuild; Qt does not). The two visible ones, at
the user's call (2026-12-13), `09ab851aeb`: launch warnings are skipped
only in verified channels (`80f75469e9`), and an extension with a space
counts as none, so the file opens through "Open with" (`cc3bc6cfa9`).
Not taken: Opus DRED/FARGAN (not compiled here), FFmpeg's HEVC and IAMF
fixes (newer than 6.1; taken with FFmpeg n8.1.4, 2026-12-16, see "Frozen
dependencies"), Qt 6.12's text and SVG fixes, Hunspell 1.7.6
(unused on Windows 8+), AV1 in calls (a feature), UI and plain bug fixes,
and what touches removed code. Declined by the user: `121899bf8e`
(self-destructing video kept out of the disk cache), and `b22a68565e`'s
problem stays - with an MTProto-only proxy the updater and web files go
direct, which the README now says. Found on the way: the content
protection removal had left `FileSaveForbidden`, which kept Save As and
automatic saves off for every self-destructing document; gone in
`ac985e2c1e`. Android's side: Mini App write access (`9ec5ad6df`) and
FFmpeg's H.264 fix in its prebuilts (`283b6e914`); the rest has no
Android weakness (tgnet already asks for addresses only without a proxy
or on a fake-TLS mismatch, libvpx 1.17.0 has the four VP8 fixes, and the
album layout there is float-based with minimum sizes).

Decided by the user (2026-12-13): a Mini App page asking for geolocation
is prompted every time - WebView2 shows its own prompt today and may
remember an Allow (`lib_webview` denies permissions only for a restricted
origin, the web proxy). Owed with desktop's location half (see "Picking
or finding a location"): handling the request ourselves needs a
`lib_webview` fork.

**Hardening part 12, the upstream security review** (2026-12-21/22,
`08f8ab3751`..`6c70d9675a`; released as **`ga6a8ca9`**, full build
51022439921, green on its first try, 2026-12-22, with the paid-feature
links' toast `b3fdd8b944`): every commit past the last review
read in full, nine reviewers' verdict files kept in the session's
scratchpad - tdesktop `dev` `2ace1e8945`..`00e0d90e6e` (269 commits, 267
pushed by upstream on 2026-12-16), lib_ui 218, tgcalls 135, lib_webview
77, lib_base 36, rlottie 6 past our bases, FFmpeg `release/8.1` past
n8.1.4 (43) and desktop-app/patches past `76c76d4` (49). DrKLO had no
release past 13.4.6. Invisible, taken:
- tdesktop: a document's bytes for its thumbnail copied on the main
  thread (`c066288360`); late edit-media results after the message is
  deleted (`773d906efa`, and the same guard on our photo editor); a
  refreshed voice cancelling its waveform count (`0f078dfabd`); the
  session's and a resolving connection's child under their locks
  (`7e7a61739d` by hand, `d03d4bf912`); looping videos' reader bounded
  (`7b9ab3d9f4` - its `FrameSeek` condition is from a feature we lack and
  had applied as text); forum video userpic masks that outlive the view
  (`ba17f5cd42`).
- FFmpeg: 51 fixes no release has (`5534c80da5`, see "Frozen
  dependencies").
- lib_ui (`42546e1a4c`): palette icon copies kept off the shared pixmap
  cache (`9d4899fd` by hand), the links vector and skipped indexed links
  (`ba02da86` by hand, `09c7db5c`). `2b134db3` is not needed: our Qt
  6.12.1 patches 0087 and 0089 already bound it.
- lib_webview: the Windows-logon-lockout flag (`d2efba0e`), web proxy
  folders no longer left in %TEMP% (`ef03bbfd` by hand, `6834089b2e`).
- tgcalls (`6c70d9675a`): a state change after stop (`eee7f4c`), the SCTP
  restart posted (from `ffbf1c8`), the broadcast part decoders (from
  `38dcea1`, which upstream fixed only in its new macOS copy).
Visible, each the user's call (2026-12-21/22), all taken:
- Restore shells keep chat names private (`381307fc58`: `047155f21c`,
  `83bd735ce0`, `a1c8c51360`).
- Web view pages (`2f9e9c0a87`, lib_webview `17cbe3f`): downloads a page
  starts are cancelled everywhere (`6ac34a06`); camera and microphone are
  asked in our own box every time, every other kind but autoplay refused
  unsaved, and answers WebView2 saved earlier reset (`5adb8134`,
  `0ce0e639`, `e87c92e7` by hand); a page's dialog closes when the app
  locks (`e3a57ac0`). A question box closed any other way now answers no.
- Bot private ("ephemeral") replies in groups never turn public when the
  bot's message vanishes - text, files, voice, location, captions with a
  private command, quotes of a private version (`a8d653a352`..
  `7e50158345`, twelve upstream commits from `8df1472f3b` to
  `d8b000dc4c`; the porter's log lists each). Albums too since
  `84dd9eeb0a` (2026-12-24, ours): one whose reply vanished mid-upload
  fell through to the group's public album; now it is dropped, as a
  single file is.
- Start links send at once only from the bot's own chat (`98de72f87c`,
  `52fbd0f1c1`).
- A trimmed video's cover is always a kept frame (`0b7c2a8fed`,
  `f0c4b7d868` and `941a6add53` by hand).
- Look-alike domains under non-Latin endings are suspicious (`c5370ddaae`,
  lib_ui `70a2db3d`).
First not taken, then taken on 2026-12-24 (the user): a focused button's
double activation (lib_ui `a8328500`) and painting with a failed painter
(`35205a2b`, merged by hand: no `_batch` here) - lib_ui `d98b3675` and
`70282824`, pinned in `a0ce51721b`. Seen, then fixed in general on
2026-12-24 (`72fe2a9fc7`, the user's call): a box opened by a late
callback after locking drew over the passcode lock (`showOrHideBoxOrLayer`
had no lock check; upstream patches only call sites, all in deleted gift
code). Now **nothing opens over the passcode lock**: a box or layer shown
while it is up is built in a hidden layer stack, so its caller can finish
setting it up, and destroyed on the next event-loop pass, as locking
destroys the open ones. Let through: the lock screen's own Log out
(`showBoxOverPasscodeLock`). Deferred to the unlock: the terms box (which
could open over the lock before, "decline and delete" included), a forced
logout's explanation and a server popup (`Application::afterPasscodeUnlock`,
one pass after the windows drop their lock screens). Toasts are refused the
same way (`MainWindow::toastParent`, the main window's two `Show`s; parity
with Android's `263678898`, which refuses its dialogs, sheets, bulletins and
menus while locked).
Android's counterparts: see its notes. **The first build compiled all of
it** - these were the porter's least certain spots (no compile mode then),
kept as the places to look if a later change breaks them:
`TextWithEntities`/`TextWithTags` in `api_sending.h` through the
precompiled header only, `Fn<SendFilesComposerReply()>` with that struct
forward-declared in `history_view_compose_controls.h`, `crl::guard` around
lambdas returning a struct, `IsAnchoredEphemeral` with a raw
`HistoryItem*`, `base::install_event_filter(_caption->rawTextEdit(), ...)`
- each as upstream has it.

**After it, 2026-12-22/23** (`b3fdd8b944`..`20ba232ad7`, the user's requests): every remaining
way into a removed money feature says "LoogriGram doesn't support Telegram's paid features." (see
"Removed"), links into removed non-money features say "LoogriGram can't open this link." or open
the page that is left, every "Update" button runs our own update check ("Our own updater"), and
a Mini App's share-to-story and QR scan say LoogriGram's own words. Released as **`g20ba232`**
(full build 51287821232, green on its first try, 2026-12-23).

**Then, 2026-12-23/24** (`45c4efff2b`..`8a24b57fdd`): upstream's RHI renderer recovery and the
Thanos effect's two fixes (see "Qt 5, not Qt 6"), the last of the live video stream and the story
viewer's like button (see "Removed": Stories), and the leftover sweep (see "Removed"). Released as
**`g8a24b57`** (full build 51560104303, green on its first try, 2026-12-24).

**Then, 2026-12-24/25** (`a0ce51721b`..`33deef302e`, the user's fixing pass): nothing opens over the
passcode lock, toasts included; inline geo bots asked at every search; a poll answer's place can be
replaced; a private-reply album whose reply vanished is dropped; lib_ui's two picks; the leftover
sweep's second and third passes (see "Removed"); the small WebRTC batch (above). Released as
**`g33deef3`** (full build 51746302525, green on its first try, 2026-12-25).

**Then, 2026-12-25** (`08ff9ea1c7`..`80a7470d19`): the leftover sweep's fourth pass (the article
editor's edit mode and last API, `Ui::Connect`), the startup `QWindow` connect warning and the
precise-timer burst fixed (see "Qt 5, not Qt 6"), the transfer's `CHANNELS_TOO_MUCH` limit box,
and map tiles named `LoogriGram/<version>`. Released as **`g80a7470`** (full build 51784777992,
green on its first try, 2026-12-25).

**Then, 2026-12-25/26** (`ffaf4b2cb0`): a finished call's debug statistics are no longer sent to
Telegram (`need_debug` ignored; Android's side, with its log upload and the rating's technical
information, is its `8c35ad84f` and `74134f8b9`). Released as **`g93b12a7`** (full build
51852597728, green on its first try, 2026-12-26). With it, everything open from the 2026-12-24
handoff is done and nothing is owed to Android.

**Then, 2026-12-26** (`87e0d06f05`, lib_ui `16b94622`): the pull to the next unread channel
deleted, with upstream's option for it, the slide from below and ElasticScroll's pull support
(see "Removed"; Android's side is its `3f81e08b9`). Released as **`ga7bc2ce`** (full build
51928880786, green on its first try, 2026-12-26), the first compile of the change. Nothing is
owed to Android.

**Then, 2027-01-01** (`e12d36244a`): the emoji button at the left, before the attach button, as
on Android (see "Added"), and `mode=compile` in CI (`ef96151188`, see "Building"). Released as
**`g0bece58`** (full build 53121782629, green on its first try, 2027-01-01), the first release
built from a compile run's tree. Nothing is owed to Android.

**Android's Java review** (2026-12-10, upstream Android 12.10.1 to 13.4.6;
see Android's notes) has these desktop sides: web login parameters
stripped from links opened from content (`8548a783be`, the server's URL
login answer excepted); already defended here - a link confirmation shows
a suspicious URL encoded (`IsSuspicious`), a conference drops plaintext
group call messages (`GroupCall::handleIncomingMessage`), and IV tables
clamp spans and cap cells (`ClampNativeIvTable*`, `limits.maxCells`).
Checked 2026-12-12: a shared theme's background was bounded here
already - refused above 25 megapixels before decoding
(`kBackgroundSizeLimit`; every `Images::Read` refuses above `kReadMaxArea`)
and scaled to 2960 px by `PreprocessBackgroundImage`. Plain web files did
reach private and loopback addresses, and now come only from public ones
(`4cd77fc219`): `WebLoadManager` checks the first request and every
redirect (`UserVerifiedRedirectPolicy`; http(s), no https -> http, at most
five), resolving a name asynchronously - but not when a proxy makes the
connection, where a local lookup would only tell the local resolver what
is fetched; literal addresses and `localhost` are refused either way.
Android's side: `HttpImageTask` and Mini App downloads (`db86a222e`).

**Our library forks** (the user's choice, 2026-12-09): Telegram's own
libraries publish no versions - one running line each, moved in step with
the app - so a later commit brings everything before it (`lib_ui` 177
commits past our pin, with "Removed custom Painter subclass" among them;
`tgcalls` 135, WebRTC M159 included). To carry only security commits,
`lib_ui`, `lib_base`, `tgcalls` and `rlottie` are forked under
romanimpair-jpg, each with a default branch `loogrigram` that starts at the
commit this tree pinned and takes upstream's fixes by `cherry-pick -x`, so
each names its original. Checking upstream is a compare against the
original's branch; never press GitHub's "Sync fork" on `loogrigram`, which
would merge everything. Switched, released in `ga95453d`: `d31b1b2dd0` (`lib_ui`
`fe967fe`, `lib_base` `87dc77c`) and `57bb8c2603` (`rlottie` `232e5b0`,
`tgcalls` `8ea04d6`); their messages list what each carries and how the two
hand merges went (`487fe9c` in `lib_ui`, and `rlottie`'s hardening onto
`upstream-fixes`, keeping our budgets and cycle search). `lib_ui` also has
one commit of ours, `fe967fe`, building `1b30b82`'s hashing with Qt 5
(and since 2026-12-23 three more, `90ac6d99`, `25dbe89d` and
`63f691b6`, below). The
forks carry no `LoogriGram:` lines: `git log <old pin>..loogrigram` in a
fork is its whole deviation, and each pick names its original. Android took
the `tgcalls` fixes that apply into its own copy (`e1974e3bd`).
A fifth, **`lib_webview`** (2026-12-14), exists for a change of ours rather
than upstream's: the user accepted "ask every time" for a Mini App page's
location knowing it needed one. Branch `loogrigram` = the pinned `71301e3`
plus `313472c`, which hands WebView2's geolocation permission requests to
a `PermissionRequestHandler` set on the Window, answers them through a
deferral and turns `SavesInProfile` off, denying when no handler is set;
pinned in `fad13d663b`. Like the others it carries no `LoogriGram:` lines.

For Qt 6 (2026-12-16), `lib_ui`'s `loogrigram` moved `1c386fdf` ->
`62684ae5` (pinned in `d20a8fdb06`): `e320b9fa` = upstream `8a8e048b` ("Use
Qt RHI renderer" visible on Windows Qt 6 builds, where it was on but
hidden), `ea45b82a` = `bb2bfff3` (no RHI rendering while the device is
lost), `85ca8c7f` = `18cab49d` (RHI image uploads retried after resource
creation fails; one conflict, on the `#if` line, whose
`DESKTOP_APP_DISABLE_PRIVATE_QT_API` guard this branch lacks), and
`62684ae5`, the Direct3D 11 / Metal / OpenGL half of `b4bbb39f` by hand (a
software RHI device such as WARP is refused). Not taken: `3f3ddb15`, which
narrows a crash check (`CrashCheckFirstFrame`) the branch never had, and
`b4bbb39f`'s Vulkan half, which sits on commits the branch does not have.

From the upstream review (2026-12-21/22, see "Hardening part 12"), the
forks' `loogrigram` heads moved: `lib_ui` `62684ae5` -> `11a8ee43`
(`509a1df2` = `9d4899fd` by hand, `407111c4` = `ba02da86` by hand with
`09c7db5c`, `11a8ee43` = `70a2db3d`); `lib_webview` `313472c` -> `698047f`
(`bde1694` = `d2efba0e`, `2a15423` = `6ac34a06`, then by hand `f754bed`
from `e3a57ac0`, `17cbe3f` from `5adb8134`/`0ce0e639`/`e87c92e7` onto our
own permission handler, and `698047f` from `ef03bbfd` - no macOS or Linux
stubs for its new functions, so lib_webview links on Windows only now);
`tgcalls` `8ea04d6` -> `d3db406` (`7b4e64d` = `eee7f4c`, `dd0b35e` from
`ffbf1c8`, `d3db406` from `38dcea1`). `lib_base` and `rlottie` had
nothing to take.

`lib_ui` `11a8ee43` -> `90ac6d99` (2026-12-23, pinned in `94980cb7df`,
released in `g8a24b57`), a second commit of ours and a deletion rather than a
pick: `Rhi::Renderer` loses `renderOffscreen()` and `renderOnscreen()`,
which upstream `6d1596e6` added for a host owning the on-screen pass
and which only the live video stream's borrowed group call viewport
used (see "Removed": Stories). Upstream still has them, so a later pick
that touches `ui/rhi/rhi_renderer.h` may need them left out by hand.

`lib_ui` `90ac6d99` -> `25dbe89d` -> `63f691b6` (2026-12-23, pinned in
`4fb98f029c` and `5d044fb8ba`, released in `g8a24b57`), two more deletions of
ours, the last of the live video stream in the library:
`25dbe89d` drops `InputField::setMode` (upstream `0cd69520`), which
only the compose controls called, to switch their field to
`NoNewlines` for a stream's comments; `63f691b6` drops
`Ui::Text::CustomEmojiTextBadge` (upstream `7d1c1583`) with its
`st::customEmojiTextBadge`, last drawn as the stream's LIVE badge in
the messages panel's VideoStream mode (`0ae9649cfd`), its other users
gone earlier with payments, AI compose, the stars rating and the story
viewer; `st::customEmojiTextBadgeMargin` stays for the tag info box.
Upstream still has both, so a pick touching
`ui/widgets/fields/input_field.*`, `ui/text/custom_emoji_text_badge.*`
or that part of `ui/widgets/widgets.style` may need them left out by
hand.

`lib_ui` `63f691b6` -> `f2d829f5` -> `db60f79c` (2026-12-24, pinned in
`8006d49e47` and `a9e32b2ca5`, released in `g8a24b57`), two more deletions of
ours from the leftover sweep (see "Removed"): about forty APIs only
removed features called, and the HTML block and table import only the
article editor reached. Upstream keeps them, so a pick touching
`ui/text/text_html_tags.*`, `ui/widgets/fields/input_field.*`,
`ui/widgets/elastic_scroll.*`, `ui/widgets/separate_panel.*`,
`ui/widgets/buttons.*`, `ui/emoji_config.*` or `ui/rp_widget.h` may need
them left out by hand.

`lib_ui` `db60f79c` -> `d98b3675` -> `70282824` (2026-12-24, pinned in
`a0ce51721b`, released in `g33deef3`): upstream `a8328500` and `35205a2b` (see the
hardening's "First not taken, then taken" above), the second merged by hand.

**WebRTC: a small batch instead of M159** (2026-12-25, the user's call
after a review of the M159 move on 2026-12-24; released in `g33deef3`). The
full move was then planned in detail and **parked** (the user, 2026-12-25:
not worth it at this time - about 4-6 sessions here and 8-11 on Android,
more if channel live streams stay playable, since M159's tgcalls no longer
plays broadcast parts and its in-app player would have to be ported). M159 is a
feature import - tgcalls 275 files with group calls on a new engine,
stream playback moved into the app, a DRED model fetched through a new
API - and none of the WebRTC CVEs it fixes that calls reach is missing
here: CVE-2026-9119 (NetEq) and -12466 (screen capture) are in the 18
of `3c6ba7ff72`; the others mapped to WebRTC commits are in code M123
lacks, does not build, or tgcalls does not call. Taken, all invisible
but the first point's relay-only calls behind a proxy:
- tgcalls `d3db406` -> `10db562` (`51cb7e6cd0`), upstream `4f025c69`
  with `webrtc::` -> `cricket::`: with "use proxy for calls" on, the
  10.0.0/11.0.0 engine (the one calls with current official apps most
  likely use) is relay-only - it stored the proxy and never read it, so
  a call could connect peer-to-peer, directly; with P2P off or a proxy,
  the other side's hostname candidates are no longer looked up through
  the system resolver.
- `ac658b1473`: tg_owt stays `a9d098a`; its stage applies our
  `Telegram/build/prepare/tg_owt_patches/*.diff` (see "Frozen
  dependencies"): 0001 = WebRTC `7582fe4ba984`, a response to an
  authenticated STUN request that carries no MESSAGE-INTEGRITY is
  discarded, not taken unauthenticated (tg_owt has it on M159 only);
  0002 = WebRTC `ba511622a249`, a VP8 frame libvpx decoded with errors is
  refused and a key frame asked for.
- `lib_webrtc` `52636e8` -> `488652a` (`7c2d3b6a9e`), the next commit
  alone (not forked): an oversized incoming call frame is dropped
  instead of crashing the app.
Android: `0e6cac699`, `02075e1f5`. For the next full build, least
certain: the tg_owt stage's patch loop in CI (run in cmd locally against
`a9d098a`'s files) and 0001 compiling (written for M123, its names
checked). Missing either way: WebRTC's fixes after M159's branch point
(2026-11-07) but `7582fe4b`; libSRTP 2.8.2/2.8.3's are unreachable here
(they need MKI or cryptex, which WebRTC does not use).

Left for later, each a bigger change, in the user's order: FFmpeg 8.1 (done
2026-12-16, n8.1.4 - "Frozen dependencies"), the WebRTC M159 rebase
(reviewed 2026-12-24 and deferred - the small batch above), and Qt 6
last - the only way to fix the Qt 5.15 CVEs we can reach
(CVE-2026-116337, -8168, -16762, -101201); Qt 6.12.1 fixes all four and
shipped in `g515799d` (2026-12-17, "Qt 5, not Qt 6").

---

## Settled rules — do not re-litigate

These were decided with the user and cost real discussion. Ask before
revisiting any of them.

- **Desktop and Android stay in parity, both ways** (2026-10-03): whatever
  is removed, added or modified in one client is done in the other too —
  in the same stretch of work, or recorded in that client's notes as owed.
  Don't ask per change; ask only when a change looks wrong (either client
  can be: this one's code once removed *free* suggested posts against its
  own money rule, restored in `12f173a996`/`f7bbe51779`) or has no
  counterpart (Windows packaging, the tray). Check against the other
  client's commits, not only its notes. Android's notes:
  `loogrigram-android\LOOGRIGRAM.md`.
- **Both READMEs stay current** (2026-10-04). `README.md` is the public
  description, and GitHub shows the copy on `dev`, the default branch. Any
  change a user could notice - removed, added or changed behaviour, a
  default, installing or updating - updates the README in the same stretch
  of work, on `patches` and on `dev` alike (identical files), and a change
  mirrored to Android updates Android's README too. Written for someone
  deciding whether to install; maintainer detail stays here. `dev` gets the
  commit without a checkout: build it on `origin/dev` with a temporary
  index and `commit-tree`, then push it to `dev`.
- **No money operations at all, in either direction.** Not paying, not being
  paid: Premium, Stars, TON, gifts, giveaways, paid media, paid posts, paid
  reactions, paid messages, boosts, Business, earnings. Delete, don't guard.
  Don't ask per surface, and don't stop at the paying half.
- **Premium is honoured for nobody** — ours or anyone else's. Everyone looks
  the same, and Premium-locked tools are not drawn at all (no padlocks).
  Channel boost levels are treated the same way. Two exceptions the user
  chose: the notice for someone who accepts messages only from Premium users
  keeps its wording, and chat folders past the free limit stay drawn dimmed,
  opening the plain limit box.
- **Delete removed features; don't guard them.** No forced getters, no
  `if (true) return;`, no inert stubs. Remove the code, its call sites, its
  resources and its dependency. Rewriting upstream code deeply is in scope.
- **Hidden, not refused.** Inbound money and story messages are still
  created and live in history, just empty and invisible (see "Hidden content").
- **Server state is round-tripped, not changed**, where we merely stopped
  showing a setting: admin story rights are kept on save; `stories_muted` and
  the story reaction notify setting are read and sent back unchanged. The one
  deliberate exception is revoking a bot's emoji-status permission.
- **Read receipts are sent.** Architectural; see Ghost mode. Do not
  re-attempt suppressing them.
- **Delivery reports are sent.** Only Gateway login codes use them, and
  blocking them makes services resend by SMS.
- **Describe UI by position and function, not by `lang.strings` text.** The
  cloud language pack renames many labels ("Invites", not "Groups &
  channels"), so the source text is often not what is on screen.
- **Security work closes holes and changes nothing users see** (2026-12-09).
  Third-party libraries (FFmpeg, libvpx, OpenSSL, WebRTC, SQLite...) may be
  bumped within a compatible line. Telegram's own libraries (`lib_ui`,
  `lib_base`, tgcalls, `lib_webrtc`, the cmake helpers) get only their
  security commits: a bump of one brings upstream's features with it.
  Upstream's hardening is taken where nothing visible changes; anything a
  user would see, a new confirmation say, is decided with the user one at a
  time. Qt 6 comes last, and only if the white flash stays gone. This
  narrows the dependency freeze (see "Frozen dependencies"); it does not end
  it.
- **MicroTeX's warnings stay** (2026-12-10): `D9025 overriding /W4 with
  /W0` on every MicroTeX source, and C5038 / C4265 from its headers via
  `iv_markdown_microtex.cpp`, on full rebuilds. They are upstream's, and
  "we're not forking microtex". Don't raise them again.
- **Every user is new; nobody gets special handling for it** (2026-12-10):
  with contacts gone everyone is unknown, so there is no block/report bar,
  no new-user card or "changed photo/name" lines, no link hiding, and no
  nudge toward auto-archiving (`38ad40ca5d`, `38596b0cf4`; Android the
  same). Upstream's newer "hide links until you reply" is declined.
- **Content protection is not enforced** (2026-12-10): "Let them screenshot
  anything ... This is actually a feature!" Copying, saving and screenshots
  work on protected chats, protected messages and view-once media
  (`538021b81d`; Android the same). Forwarding them stays hidden only
  because the server refuses it.
- **No previews of received SVG files** (2026-12-10, upstream
  `393e9b0dc8`): `a1eb7795ae`.

---

## What changed

### Ghost mode

One master toggle, **default on**, in the main menu beside Night Mode
(`window_main_menu.cpp`, `menuIconStealth`). Stored via the KV prefs facility
(`Core::Settings::ghostMode`), not the binary stream — upstream's `AGENTS.md`
recommends this for simple flags and it avoids the append-only ordering trap.

Suppressed while on: typing/activity broadcasts (group-call *speaking* is
exempt, `SendProgressManager::skipRequest`) and online presence
(`Updates::updateOnline` reports offline). Deleted outright, not tied to the
toggle: reading telemetry (per-message dwell time and scroll depth) and post
view-count contributions — `ReadMetrics`, `ViewsManager` and the list-side
tracker are gone. Story views went with stories.

Server-side half, `Session::applyGhostModePrivacy`: **Last Seen → Nobody** and
**hide read date** (`hide_read_marks`, free, not Premium). Applied once per
account on first login (a KV pref remembers it, so changing Last Seen by hand
later is not undone on the next start) and again on every explicit enable.
Never reversed. Last Seen keeps its "Always share with" list (`5bc269bedd`,
the user's choice, as on Android): `UserPrivacy::saveNobodyKeepingAlways`
reads the rules fresh and saves them back as the privacy box saves Nobody,
"Never share with" dropped as meaningless there. Until then this saved a
bare Nobody while its comment claimed the lists were kept - **`setPrivacy`
replaces the whole rule set**, and `ignoreAlways`/`ignoreNever` only mean
"send no list", so both lists were wiped.

**Delivery reports are sent, deliberately.** Ordinary chats have no delivery
receipt (one tick means the server has it). The only report the client sends
is `messages.reportMessagesDelivery`, for messages carrying
`report_delivery_until_date` — login codes sent through Telegram Gateway — and
it tells the sending service the code arrived. Kept by choice (2026-09-19).

#### Read receipts are deliberately NOT suppressed

Tried and reverted. `messages.readHistory` both notifies the sender and sets
the read position other devices sync from, and the API has no way to do one
without the other. Suppressing it made everything read on desktop reappear as
unread on the phone. Hiding the read *date* is the part that can be had at no
sync cost. **Do not re-attempt this** — it is architectural, not a bug.

#### Traps in the ghost-mode code

- `Updates::updateOnline` also drives `checkAutoLock`, `saveCurrentDraftToCloud`
  and, when quitting, `quitPreventFinished()`. Early-returning breaks passcode
  auto-lock and cloud drafts and **hangs shutdown**. Only the reported value is
  changed.
- Do **not** intercept at the MTProto layer. Request ids are returned to callers
  before the send, so dropping there strands callbacks and deadlocks
  `Histories::sendReadRequest`'s queue.

### Removed

All deleted, not gated. Roughly in the order they were done.

- **Ads** (~4,500 lines): the message pipeline, the viewer's playback ads,
  `Data::SponsoredMessages`, `MessageFlag::Sponsored`, the fake-webpage
  `HistoryItem` constructor ads were built on, and sponsored **peer search**,
  which had never been gated at all.
- **AI compose** (~8,000 lines): rewrite, translate, tone presets, the
  article-editor pill, the caption button, the shortcut, the experimental
  toggle, the `addstyle/` deep link's handler (the link says LoogriGram
  can't open it since `70d01869e6`, see "Links into removed features"),
  and later the article editor itself.
  Extracted rather than deleted, because they were not AI: the paste-as-file
  helpers (`ui/controls/compose_text_helpers.cpp`), `ComposeTooltipManager`
  (`history_view_compose_tooltip.cpp`, used by the send-as-file tooltip) and
  the button style now called `historyComposeInnerButton`.
- **AI summaries of long messages** (`7a7e00adcb`, 2026-11-11, the user's
  request on Android - "the compact text button"; Android `62daba16`): the
  round button beside a long message (stars, two arrows) that swapped its
  text for a summary under a "Summary" header. Gone from
  `Api::Transcribes` (`SummaryEntry`, `toggleSummary`, `summarize`,
  `checkSummaryToTranslate`), `HistoryItem` (`summaryEntry`,
  `canBeSummarized`, `MessageFlag::HasSummaryEntry`/`CanBeSummarized`),
  `Element` (`SummaryShown`), `Message` (the button, the `SummaryHeader`
  component, `history_view_summary_header.*`), `TranscribeButton`'s
  summarize mode and `TranslateTracker`. The fast share button is laid out
  as it was before the summarize button squeezed in beside it. The
  server's `summary_from_language` is still parsed and ignored. Not the
  same thing, and kept: `Iv::FlattenRichPageSummary` (a rich article's
  one-line text), the translate box's article summary row, storage's
  `TaggedSummary`, the iCal `SUMMARY:` line, `MarkdownDetails`'
  `<summary>` styles and the admin log's group summaries.
- **Large emoji**, with `EmojiImageLoader::prepare` and
  `Ui::Emoji::SourceImages`. `st::largeEmojiSize`/`Outline` survive:
  `data_custom_emoji.cpp` sizes `SizeTag::Isolated` from them.
- **Premium, entirely.** `premium()`, `premiumPossible()`,
  `premiumCanBuy()`, `premiumBadgesShown()` and their producers are gone; the
  account is treated as never premium, every caller took its non-premium
  branch, and anything only a premium account could reach was deleted. The
  upsell entry points (`Settings::ShowPremium` and friends), the premium 3D
  renderers (with `Resources/art/premium/` and its `.obj` → `.binobj` build
  step), the subscription and Stars/TON settings. Premium stickers, the
  Premium sticker category and locked message effects are not drawn. Limit boxes still explain the server's limits; only the link that
  sold a way past them went. Where the text was nothing but a pitch, the
  surface went.
- **Premium badges and emoji statuses, for everyone.** Not one painter but
  two, plus a slot in the message bubble that belonged to neither. The
  machinery that only kept an animated status moving went too
  (`PeerListRow::_statusIconRect`, `updateRowStatus`, the badge rect in every
  `CachedRow`), and statuses no longer tint profile headers or call panels.
  Bots asking to set one are refused with `USER_DECLINED`; a bot already
  holding the permission has it **revoked** when its full info arrives, and
  mini apps asking for it are answered "cancelled". Left on purpose: the
  verified check and scam / fake / direct badges (warnings, not purchases),
  and `EmojiStatusPanel`, which is also the custom emoji picker for topic
  icons.
  **Lesson: a gate in front of two painters is not a removal, and a third
  painter can have its own slot.**
- **Money, in both directions.** Stars, TON, gifts (sending, receiving,
  collections, resale, auctions), giveaways, paid media, paid posts, paid
  reactions (`Data::Parse` drops `paid_reactions_available`;
  `MessageReactions::change` keeps no entry for one a message arrives with, and
  the export leaves it out), paid messages (the price setting,
  and see "Paid messages" below), invoices and payments, suggested posts with
  a price, affiliate programs, channel earnings and ad revenue, `Ui::StarsRating`.
- **Boosting**, both sides: applying a boost (it spends a Premium slot), the
  boost box, the Boosts page, `AskBoostBox`, boost links (they opened the
  channel or nothing; they say paid features are not supported, see below)
  and every level-locked admin option — auto-translate, the
  appearance box (colours, background emoji, profile colour and emoji,
  emoji status, wallpaper), the group emoji pack chooser, and channel custom
  reactions (channels get the standard ones). Kept: free voice transcription
  in boosted groups, because it is not an admin option.
- **What is left of them says so** (the user's request, 2026-12-22: every
  place taken out for its tie to real-world money leads to one message, a
  boost link and a TON link alike). Whatever can still be reached of a
  removed money feature shows "LoogriGram doesn't support Telegram's paid
  features." in a toast (`LoogriGram::Lang::PaidFeatureUnsupported`), where
  it did nothing, opened the channel or the peer, asked the server about an
  unknown link, or said "can't open this link" or "not supported on
  Desktop". A request a caller waits on keeps the failure it already
  handles; the toast comes with it. It covers:
  - links, t.me and tg:// in any form: boosts, invoices, Premium offers and
    multi-gifts, gift codes, the gift selector, Stars and their top-up,
    collectible gifts, auctions, gift previews and collections, invite
    links that charge Stars, and the `tg://settings/` paths into Premium,
    Stars, TON, Business, gifts, paid messages and Premium's settings;
  - TON: `ton://`, `tonsite://`, `tc://`, `.ton`/`.adnl` addresses and
    `tg://ton`, from messages, bot buttons, Mini Apps and Instant View;
  - Mini Apps: an invoice (still told "cancelled"), a prepared message that
    is an invoice (`USER_DECLINED`), emoji status requests;
  - chats: ticking off a to-do task, the transcribe padlock, a send refused
    with `PREMIUM_ACCOUNT_REQUIRED`, a custom emoji reaction left from a
    subscription, a premium sticker, premium custom emoji chosen, pasted or
    added as a set.

  Commits `b3fdd8b944`, `23c6f81a42`, `5a7f87e9cb`, `41d394e3f5`,
  `2760f94b5d`, `c74a8e1c69`, `b5ae71b396`, `12a53cc80b` and `b322c982e1`;
  Android's `379f42cf3`, `f261afed0`, `e187ba68f` and `e2612c122`. Left as
  they are: what has nothing to click (an inline bot's invoice results are
  not offered; a to-do list has no Edit, where Android's has one that says
  the message), and the notices in their own words - the paid-message lock
  ("Paid messages" below), the Premium-only messages notice, and since
  `79a11a1428` (Android's `8e9662093`) a login code Telegram sends only for
  a fee.
- **Telegram Business**, the parts that are ours to set: quick replies, away
  and greeting messages, chat links, chatbots and the business bot bar, and
  Business sponsored-message settings. `data_business_common` / `info` stay:
  they carry *other people's* opening hours, location and chat intro.
- **Stories** (2026-09-19), in stages: the chat list strip, the
  `info/stories` section and profile tab, the viewer (`media/stories/`, its
  mode in the media viewer, the renderers' story paths), story state on peers
  and lists, the story parts of statistics, the data layer (`data_stories`,
  `data_story`, `data_stories_ids`), the export step and story reporting.
  `updateStory` / `updateReadStories` are ignored. A reply to a story keeps
  its text and loses the quote; story links open the peer; story link
  previews are plain articles. The story message-id range in `data_msg_id.h`
  is kept as a gap so the special ids after it keep their values. Saved export
  settings drop the old Stories bit (0x800) on read, or `validate()` would
  reset them. A Mini App's share to story says "LoogriGram doesn't support
  stories." (`StoriesUnsupported`) in a toast over the app, not upstream's
  popup pointing to Telegram's mobile apps (`eeddd295cf`, 2026-12-23).
  The group call viewport's borrowed mode (drawing into a widget the
  viewer lent it) and `PanelMode::VideoStream`, used only by the viewer's
  live video stream (gone in `6b136aeeae`), stayed as dead code until
  `63016cad0e` (2026-12-23), with `st::storiesRadius`. Three more of that
  host's leftovers went the same day. `0ae9649cfd`:
  `Calls::Instance::registerVideoStream` with its `_streams` (no
  caller), and `MessagesMode::VideoStream` (no `MessagesUi` was made in
  it) with all only it used - the stream's context menu (date, copy,
  delete with report, delete all and ban, through
  `Messages::deleteConfirmed`), the hidden-comments handshake with the
  story viewer, an admin's name line with LIVE and admin badges, and a
  pinned paid comment's highlight, unreachable since paid comments
  went. `94980cb7df`: lib_ui's `Rhi::Renderer::renderOffscreen` and
  `renderOnscreen` virtuals, which only that host called, deleted in
  our fork (`90ac6d99`); `RendererRhi::renderOffscreen`, which
  `render()` runs first, is a private member without `override`. The
  rest of the stream followed the same day, to the end of its chain.
  `4fb98f029c`: the compose controls' stream support, as nothing set
  `SetHistoryArgs::videoStream` - the stream's send-as list
  (`Main::SendAsType` and `SendAsKey` gone, the lists keyed by chat
  again, and `_onlyMePaid`, a paid-reaction leftover, with them), the
  stream overload of `Ui::SetupSendAsButton`, the write-only
  `_videoStreamAdmin`, the field's switch to `NoNewlines` (and lib_ui's
  `InputField::setMode`, `25dbe89d`), the show/hide comments button
  with its new-comments dot, styles and `chat/input_comments_*` icons,
  `updateFeatures()`, `ComposeFeatures::emojiOnlyPanel` and
  `videoStream`, and `storiesChooseSendAs`. `2da0c3b0d0`:
  `GroupCallOrigin::VideoStream`, which nothing made since
  `data_stories.cpp` went, with `Calls::GroupCall::videoStream()` and
  its branches in `calls_group_call.cpp`, `calls_group_members.cpp` and
  `calls_group_messages.cpp` (`kMaxShownVideoStreamMessages`), the
  never-called `Calls::GroupCall::origin()`, `messagesFrom()` (now
  `joinAs()`), the stream's saved send-as on `Data::GroupCall`
  (`saveSendAs()` and the rest; `default_send_as` is not read),
  `creator()` and the write-only `Messages::setApplyingInitial()`.
  `5d044fb8ba`: lib_ui's `CustomEmojiTextBadge` (`63f691b6`), whose
  last user was the stream's LIVE badge. `39e58b3155`: the compose
  controls' `styles/style_calls.h`, there only for the stream's
  paid-reaction badge. **Nothing serving the live video stream is
  left.** What stays is live or protocol: `GroupCallOrigin` with
  `Group` and `Conference`, the session's group call registry
  (conferences), RTMP's single-source volume, the chat send-as button,
  `storiesComposeControls` (the group call message field draws with
  it) and the schema's stream types (`messageMediaVideoStream` parses
  to nothing). The story viewer's like button beside the field, which
  that pass found dead, followed on 2026-12-24 (`5c2e4c5a9b`), to the
  end of its chain: `ComposeFeatures::likes` (nothing set it),
  `SetHistoryArgs::liked`, `likeToggled()`, `likeAnimationTarget()`,
  `initLikeButton()`, `updateLikeShown()`, `updateControlsParents()`
  (it moved the button into the write restriction's bar where only
  Premium users may reply) with that bar's rescue and resize handler
  for it, its room beside the Premium-required notice (0 wide in the
  only style in use), the style's `like` and `liked`, `storiesLike` and
  the `chat/input_like` icons. **Nothing serving the story like is
  left.** What stays is live: `hasSendableContent()` (the record and
  bot command buttons read it), lib_ui's `IconButton::setIconOverride()`
  and the Premium-required notice. The viewer's reply area's last
  leftovers - the compose controls' `focusedValue()`,
  `tabbedPanelShownValue()`, `recordingActiveValue()`,
  `fieldMenuShownValue()`, `isRecordingPressed()` and the descriptor's
  `panelsLevel`, `voiceCustomCancelText` and `voiceLockFromBottom` -
  went in the leftover sweep (`9a85fc6138`, below). `panelsParent`
  stays: upstream never set it either.
- **Suggestion popups**: the emoji suggestion controller, the emoji panel's
  `:shortcode:` tooltip and the sticker half of field autocomplete (a lone
  emoji offered stickers even with the setting forced off), with their three
  settings; their slots in the stored settings streams are read into nothing.
- **Greeting stickers**: an empty chat offered a random sticker to send. It
  now shows the plain "No messages here yet" line. A chat intro the peer set
  up themselves still shows, with their own sticker.
- **Trending sticker and emoji sets** (2026-10-04, `8359383304`, mirroring
  Android's `3c8b32c7`/`ad39e7b0`): never requested, cached or marked read.
  Gone: the panel's Featured section (shown when we had no sets of our own),
  the box's Trending tab and its unread counter, the trending emoji sets in
  the emoji panel, a group set chooser's fallback to them, and the
  `appearance/stickers-and-emoji/trending` deep link. `StickersSetFlag` bits
  5 and 6 and `FeaturedSetId`'s value stay unused. The two cache files are
  deleted when the map is read and their map slots are written as 0. Lang
  keys are kept. Found sets in sticker search keep the trending row layout
  and its Add button.
- **Bot verification**, icon and text: being verified by a bot rather than
  by Telegram reads as not verified. The icon went first (`8dada12a1c`); its
  note on the profile, under a bot's app terms and in a new chat's intro
  card went on 2026-10-04 (`6adee333cb`), for parity with Android. The
  verifier's own side (`verify_peers_box`) stays.
- **Nags and help**: the hover quick-reaction strip (right-click reactions
  kept), the FAQ / Features / Ask a Question rows, the "is this still your
  number?" prompt - and since 2026-10-04 (`d062a5d77c`, `c3041e5e96`) the
  rest of Telegram's help: the pre-login settings' FAQ row and the
  `tg://settings/faq`, `/ask-question` and `/features` links, now
  unsupported (they say LoogriGram can't open them since `0fe6a8d038`).
  FAQ articles in settings search stay, as on Android. The 2FA
  password reminder is kept — losing that password locks you out — and no
  longer waits on the phone-number prompt it used to queue behind. The
  "Add your birthday" and "Add your photo" top bar suggestions
  (`BIRTHDAY_SETUP`, `USERPIC_SETUP`) went on 2026-10-04 (`c9c0265100`,
  Android `a0e53171`): their spec files are deleted, and so is
  `Spec::dayDependent`, which only the birthday one used. Priorities 1 and
  3 stay unused.
- **Mapbox and Google Maps; location only on request** - the picker and
  geolocation that `680eee9198` (2026-10-04) deleted for parity with
  Android came back on 2026-12-14 under the user's rule of 2026-12-13
  (location read only right after the user asks, never by default or
  remembered; Android's removal it copied was ours, not the user's call):
  - `0d0914c99a`: the attach menu's and a poll answer's Location items,
    the picker (ui/controls/location_picker.*, picker_html, picker.qrc),
    the session's LocationPickers, Api::SendLocation/SendVenue, the config's
    venue bot and core/current_geo_location, restored by reverting
    `680eee9198` and `7785ce633d`, then changed: Leaflet 1.9.4 (bundled,
    hashes in the commit) drawing tile.openstreetmap.org instead of Mapbox
    GL from api.mapbox.com, no maps token from the app config, no location
    read on opening (upstream read Windows' location and kept it for the
    next opening) - the map's locate button asks Windows once on the click,
    Windows 10 having no prompt of its own - no reverse geocoding (it was
    Mapbox's geocoding API with the "geo" token; coordinates now), venues
    only on "Places in this area" or a search, around the pin, with our own
    pin instead of Foursquare's icons. The page is served from
    http://desktop-app-resource/, so tiles carry that Referer. Their
    User-Agent was WebView2's Edge one until 2026-12-25, and is now
    `LoogriGram/<AppVersionStr>` as Android's (the user's call): lib_webview
    `loogrigram` gained `Config::userAgent` / `WindowConfig::userAgent`,
    set through WebView2's `ICoreWebView2Settings2::put_UserAgent` (a
    runtime without it keeps Edge's), and only the map's view sets it -
    Mini Apps keep the engine's. The country table's
    minLat/minLon hold longitudes (US: -125, 25, ...): Mapbox wanted them
    first, Leaflet wants latitude first, so DefaultBounds swaps them.
  - `6a25546cfe`: a received location goes to Windows' default geo: app
    first (upstream already did), and to openstreetmap.org instead of
    maps.google.com when there is none; the export's links too.
  - `fad13d663b`: a bot's location button, a Mini App's
    web_app_request_location and a Mini App page's navigator.geolocation
    each ask every time with our box and read Windows once after an Allow;
    upstream refused the first two outright ("unavailable" / available:
    false). The page's request needs the lib_webview fork (Our library
    forks): without a handler a webview is refused geolocation, which is
    what Instant View, embeds, the web proxy and the picker get. That is
    Android's state too (checked 2026-12-16): its WebInstantView sets
    geolocation off and its article embeds install no prompt handler;
    only Mini Apps and its in-app browser (BotWebViewContainer) ask, and
    desktop has no in-app browser - links open in Windows' browser.
  Android's step 3 (the chooser lists the phone's maps apps) has no
  counterpart here: Windows has no maps apps to hand a pick to. Inline bots
  that want the user's location (bot_inline_geo) are asked about at every
  search, as on Android (`3b540d23e9`, 2026-12-24): the search waits for the
  box, Allow reads Windows' location once for that search, anything else
  searches without one; upstream sent them none. A place attached to a
  poll answer can be replaced from its preview, on our map (`d27c73c6fa`;
  upstream offered only Remove - Android's poll attach fix is its side).
- **Telegram's updater** (`DESKTOP_APP_DISABLE_AUTOUPDATE=ON`, which also
  drops the `Updater.exe` target) and **crash-report uploads**
  (`DESKTOP_APP_DISABLE_CRASH_REPORTS=ON`; Windows still writes a local dump).
- **macOS and Linux** (272 files), and upstream's other workflows.
- **Every "big animated view"** (the user's decision, 2026-10-04, both
  clients; Android `988742b1`, `1056c5c4`, `a36fbf36`, `4f7e40ea`, and
  `de2eb9db` for this preview's counterpart). In order:
  the reaction preview beside the who-reacted menu and the custom-emoji
  click handler (`3042504db8`); birthday balloons on profiles and the
  `showFinished` plumbing only they read (`101b007820`); both
  `EmojiInteractions` classes - incoming interaction actions are dropped
  before the typing manager, the top bar's "watching" goes - plus Premium
  sticker effects (a click opens the set; incoming Premium stickers are no
  longer mirrored, as upstream already did for "nopremium" ones) and effect
  playback (`7df5d4c973`); the send menu's effect picker and the selector,
  emoji-list and sticker-list "message effects" modes, which also took the
  Show argument of `FillSendMenu`/`SetupMenuAndShortcuts` and
  `history_view_fake_items` (`e50995c977`); `SendOptions::effectId`, the
  item's effect and "effect watched" flag, the effect icon line in
  `BottomInfo` and the effects catalogue in `Data::Reactions`
  (`cbdf5aac89`); and `Ui::ReactionFlyAnimation` with
  `Ui::EmojiFlyAnimation` - the burst on inline reactions, the manager's
  overlay, the reactions settings box's fly, video-chat reaction messages and
  the topic icon's fly (`6d1b3e4547`). The long-press sticker preview kept
  its Premium effect until the user's 2026-10-05 "remove" (`cb712935e5`, with
  `EmojiPack::effectPlayer`, the last effect player; Android `c92ece7f`).
  `effectIconGeometry` survives as
  `Element::bottomInfoAnchor`, which the scheduled section's processing-video
  tooltip points at.
- **Contacts** (2026-12-07, the user's request: "remove add contact button
  from profiles (and all contacts stuff from everywhere else)"; steps 1-8,
  mirroring Android's steps 1-12, whose notes hold the decisions). Nothing
  adds, edits, shares or lists a contact: the profile's and the peer menu's
  Add, Share, Edit and Delete Contact, contact notes, the photo menu's Set
  Photo For and Suggest Photo (a contact's only), the chat bar's ADD CONTACT
  and SHARE MY PHONE NUMBER (a stranger's bar shows BLOCK alone), a card's
  ADD CONTACT, a number's "Add as contact", `AddContactBox`,
  `EditContactBox`, the Contacts box (main menu, Ctrl+J, `tg://contacts`,
  `tg://new/contact`), `Data::Session`'s contact lists and
  `ApiWrap::requestContacts`. The server's contact flag stays, as data: a
  server-side contact's name updates are skipped, and the premium
  inference reads it.
  - *Pickers* built on `ContactsBoxController` (new group, add members,
    call invites, a community's suggestions) list the people we have
    private chats with, newest first: `PrivateChatUsers`, as Android's
    `getPrivateChatUsers`. "Contacts loaded" was also the startup signal
    for the dictionaries' download and the saved windows' batch resolve;
    both wait for the main chat list now, or saved windows would never
    reopen.
  - *My Contacts* is offered nowhere. A stored one shows as Nobody and is
    saved back with both exception lists until changed; "Who can find me
    by my number" labels the server's contacts value Nobody. Folders have
    one Private Chats type (both flags; a stored single flag is kept).
    Reaction and poll vote notifications are one switch each, a stored My
    Contacts reading as off.
  - Gone too: "Contact joined Telegram", the birthday hints' "Only your
    contacts...", the intro card's "Not a contact", the dead contacts'
    birthday fetch in `PromoSuggestions`, 17 styles and 22 icons.
  - Left: **Delete All Contacts** in Privacy and Security
    (`contacts.getContacts`, then `deleteContacts` on everyone, and
    `resetSaved`). Received cards still show, with Message, and VIEW opens
    their details; bots asking for our number still get it.
  - The data export's "Contacts list" (contacts and frequent contacts) is
    gone too, the user's call, as Android has no export (step 8): its type
    bit 0x004 is dropped from saved export settings when they are read
    back, as Stories' 0x800 is.

Left on purpose, being different features: the **promoted / proxy-sponsor
channel** (`Data::PromoSuggestions`, `help.getPromoData`,
`History::isPromoted`, and the `lng_proxy_sponsor_warning` label, which is
honest disclosure and also carries PSAs), and the **reader side of
auto-translation** (a channel that has it on still shows the translate bar).

**New users' special handling** (2026-12-10, `38ad40ca5d`): link hiding
(`PeerData::hideLinks`, `MessageFlag::HasHiddenLinks`); the chat bar's
Block, Report spam and Unarchive states and the forum report bar, so
`ContactStatus` exists only for users and keeps the join-request note and
the bot set-photo hint; the new-user card (`makeNewPeerInfo`) and
`History::checkNewPeerMessages`; the peer settings they read. The Block
box still pre-ticks "Report" from `report_spam`. Archive and Mute is
renamed ("New chats", `LoogriGram::Lang`) and switched off once per
account (pref `loogrigram.archive_mute_off.<user id>`), and the
`AUTOARCHIVE_POPULAR` suggestion box is gone (`38596b0cf4`).

**Content protection** (2026-12-10, `538021b81d`): `forbidsSaving`, the
copy-restriction helpers of the chat and every section list, the context
menu's checks and notice, the media viewer's and external viewer's
refusals, and `core_screenshot_protection` (`SetWindowDisplayAffinity`)
are deleted. `allowsForward`/`forbidsForward`/`allowsForwarding` still
guard forwarding, which the server refuses for protected content.

**Received SVG files' previews** (2026-12-10, `a1eb7795ae`, upstream
`393e9b0dc8`), with lib_ui `b3d0cee5` (the sanitizer rejects markers,
text and reapplied pattern paints).

**Text recognition** (2026-12-12, `1417988fc1`): upstream's macOS
feature, whose Windows stub always reported it unavailable, so none of it
ever ran here. Gone: `Platform::TextRecognition`, `RecognitionSelection`,
the viewer's recognition cache, results and Recognize button, both
renderers' overlay and the `mediaview/recognize` icons. Recognize was the
control atlas's last slot, so `kControlsCount` is 6 in both renderers.
Nothing visible changed: Ctrl+C and the menu's Copy copy the image as
before. The rescaling half of the `261b57a8d1` port has nothing to act
on. Android has no counterpart (its ML Kit went in September).

**Links into removed features** (2026-12-23, the user's request, for both
clients; Android's are in its `LinkManager`). What a link to a removed
non-money feature can still reach, it opens; where nothing is left it
says "LoogriGram can't open this link." (`lng_open_link_unsupported`,
kept compiled for this). Money links keep the paid-features message
(above).
- Settings links to removed switches open the page they were on, through
  the router's prefix match (first registered prefix wins): Chat
  Settings for `appearance/stickers-and-emoji/emoji/suggest`,
  `/suggest-by-emoji` and `/emoji/large`, Notifications for
  `notifications/new-contacts`, your profile for `my-profile/posts` and
  `/posts/add-album` (`b3c4aefa48`), as `.../trending` and
  `my-profile/archived-posts` already did. Their highlight ids pointed at
  nothing.
- A path the router doesn't know in a section it does
  (`Result::Unsupported`) says LoogriGram can't open it instead of
  upstream's "This link is not supported on Desktop.": `settings/faq`,
  `/ask-question`, `/features`, `new/contact`, and the few paths upstream
  never opened here (`0fe6a8d038`).
- `tg://addstyle` (AI compose styles, from `t.me/addstyle/` too),
  `tg://contacts` with any path, and the Android app's `tg://post` (story
  camera) and `tg://addcontact` fell to `HandleUnknown`, which asks the
  server (`help.getDeepLinkInfo`); `ShowLinkUnsupported` answers them
  (`70d01869e6`, `261405a1a2`). The `t.me/addstyle/` conversion stays: as
  a username the link would resolve "addstyle".
- An AI style link previews as the plain article the server describes,
  without its emoji or "View style" button, as story and boost links do
  (`0c4bcfc9f2`; `WebPageType::ComposeAiTone` and `composeToneEmojiId`
  are gone).

Left: story links (`/s/`, `/a/`, `?story=`, `?album=`) open the peer;
`data/storage/clear-cache` still has its button; `internal:common_groups/`
lost its only generator with the new-user card but still opens a list that
exists, and server text links can carry it.

**The leftover sweep** (2026-12-24, the user's request: find it all
once). Criterion: a declaration nothing in our tree uses, but upstream's
code at our base (app `80158983db`, lib_ui `74bc7775c`) did; what upstream
never used is its own and stays. The scanner is
`loogrigram-tools/sweep_desktop.py` (lexer `sweep_cppscan.py`, lookups
`sweep_query.py`, names kept on purpose in `sweep_keep.txt` with the
reason); it also lists write-only and never-set fields, unused
parameters, unreachable styles and struct fields, unnamed icons, dead
modules and style headers included for nothing, all heuristic, each
verified by reading. The other pinned libraries count as users of lib_ui
(fetch them into its work directory, see its docstring). Passes until
nothing unused was left: `9a85fc6138` (compose controls), `bf7be78c7c`
(api, boxes, calls, chat helpers), `76e38e4e49` (core), `2cbf485fae`
(data; the stars rating, kept nowhere visible, to its end), `ce2e388ef8`
(dialogs, export, history), `fc843ccdfd` (info, iv, media and the rest),
`f4ef2b8839` (ui), `4f6a782954` (window), `92ebb5de36`, `9af8da3250`
(styles), `e0c51b2ba8`, `b34da0653f`, and lib_ui `f2d829f5` and
`db60f79c` (pinned in `8006d49e47` and `a9e32b2ca5`; the article editor's
HTML import, about 1,500 lines, among them). 24 files went (the
`api_filter_updates`, `peer_list_widgets`, `iv_markdown_article_scroll_forwarder`,
`menu_dock`, Windows Store `windows_autostart_task`, `custom_emoji_toast_icon`,
`table_rows`, `standalone_layer_stack`, `gradient_round_button`,
`slider_natural_width`, `sliding_tabs` and `data_peer_common` modules,
`icons/menu/earn`). `notificationActionActivated()` went with its port of
upstream `c67d345ae2`: only macOS's and Linux's notifications called it.
Kept on purpose (`sweep_keep.txt`): RHI uniform-block fields (shaders read
them by layout), lifetimes and the field's `ChatStyle` (holders), what the
generated `tr::` phrases call (`Lang::details::Producer::Combine`), the
complete `colorIndex*` set, lib_ui's untouched macOS code, and names whose
base "use" was another class's.

Second pass (2026-12-24, the rest of the first pass's findings, with the
other pinned libraries fetched): `d7d8b0227d` (58 style headers included
for nothing, each checked against the using-closure of what stays),
`c1d0d64ff6` and `a79d66ecd3` (parameters only removed features read,
every caller changed; the empty leave subscriptions, Store autostart
query and help section went whole), `7d1eb08724` (fields nothing sets,
folded to their defaults per struct: the frozen-account style override,
the article editor's field and link options, gift media's descriptor
options, drifting particles' Premium options and more; with them the
rich-message metrics helpers), `1be23690c4` (`FrameFormat::NativeTexture`
and the RHI zero-copy leftovers, the article viewer's structural
selection), lib_ui `2bfad2bf` (leave subscriptions, `customizePopupMenu`,
the instant-view editor tags and HTML rich formatting, never-set toast,
scroll, box, label and image fields). `sweep_keep.txt` now takes
parameters as `Qualified::function(parameter)`; overload, override and
template false positives and fields written through methods,
references or positional initialisation are listed there. Kept:
SeparatePanel's anchor geometry and transient parent (lib_webview's
Linux popups set them).

Third pass (2026-12-25), the article editor's API left on
`Iv::Markdown::MarkdownArticle`: its public methods forward to `Impl`
under the same names, so the scanner's name counts saw them as used.
`08ded40393` removed the 32 that only the editor called (and
`history_view_message`'s control hit test at base), with about 90
helpers, the hit, drop and media-geometry types, the editable max-width
and text-empty overrides, the task marker ripple runtime and
`MediaBlock::itemRects()` / `activeItemIndex()` /
`setActiveItemIndex()`; `705ab29d5c` the edit ranges, selection, hits,
drop targets and the table rows' edit sources. The scanner then found
nothing. The edit sources themselves (`editBlock`, `editLeaf`,
`editListItem`, the table cells' `editCell`) stay: text leaf caching,
scroll state and rich page slicing key on them.

Fourth pass (2026-12-25), what the third left. `ba8961a719` removed the
eight editor methods it had kept as unused by upstream too
(`setRenderer()`, `setEditableHeightOverride()`,
`setTextLeafHeightOverride()`, `segmentLength()`,
`firstTextSegmentIndex()`, `textLeafIndexForSegment()`,
`segmentIndexForTextLeafIndex()`, `textLeafStyleForSegment()`): the
user's explicit exception to "what upstream never used stays", for
this editor API only. With them went the editable height override
(`ResolveEditableHeight()` and its nine calls), the formula caches'
renderer swapping (the renderer is now fixed at construction),
`MarkdownArticleTextLeafStyle` and the segment style lookups.
`1a9287f547` folded the editor's edit mode, invisible to the scanner
because the flag was copied through several structs: only
`iv_editor_state.cpp` set `NativeInstantViewPrepareRequest::editMode`
at base. Gone with it: the edit placeholder layer (texts on prepared
blocks and cells, placeholder leaves and their cache slots, the
placeholder paths in measuring, layout, relayout and paint), the
details state text and its `stateSkip` style, the button row's
reserved control and its two styles, the quote's `collapsedAtomic`,
the ordered-marker override, placeholder blocks for broken media, and
the history view media blocks' edit-mode spoiler activation. Kept: the
`lang.strings` keys only these used (keys are never removed). The
scanner then found nothing left in the article code.

**Pull to the next unread channel** (2026-12-26, the user's request, for
both clients; `87e0d06f05`, Android `3f81e08b9`; released in `ga7bc2ce`).
Scrolling past the bottom of a read channel or topic jumped to the next
unread one. It rode the elastic overscroll, so only a precision touchpad
or a touchscreen reached it, never a mouse wheel. Gone with upstream's
option for it, "Swipe to the next unread channel": `PullToNextChannel`,
`Core::Settings::pullToNextChannel()` and the `historyPullNext*` styles.
The settings slot stays, written as 0 and read and discarded, because the
blob is positional, and so do the seven `lng_pull_*`, `lng_release_*` and
`lng_settings_pull_to_next_channel` keys. The sweep took the slide from
below that only it asked for (`SlideDirection::FromBottom`,
`SectionShow::slideFromBottom`, `SectionSlideParams::fromBottom`), and
lib_ui `16b94622` (pinned in the same commit): ElasticScroll's pull
distances, content bottom inset and movement state, and the Virtual
overscroll type with its pull curves, which only the stories strip used.

### Paid messages

A user who charges Stars per message is **locked**, like one who only accepts
Premium senders: no compose field, a padlock in the empty chat, padlocked
rows in share and recipient pickers, and one line from
`LoogriGram::Lang::PaidMessagesLocked`. Tracked as
`UserDataFlag::HasRequirePaymentToWrite` (the hint in the user object) and
`RequiresPaymentToWrite` (the answer for us, from full info or
`users.getRequirementsToContact`). A payment-required error from the server
locks them too (`Api::LockPaymentRequired`). Messages *they* sent us say
nothing about what they charge us, so unlike the Premium case the history
heuristic does not clear it.

### Hidden content

Gifts, giveaways, invoices, paid media, payments, prizes, priced suggested
posts, boost notices and story-carrying messages are hidden
(`core/loogrigram_hidden_content.*`).

**The item is still created and still lives in history — but empty.** The
server tracks what we have read by message id, and the read position only
advances past messages we have. Drop one and nothing ever marks it read, so
the chat keeps an unread badge that scrolling cannot clear — the same
coupling that made read-receipt suppression get reverted.

So the **TL type is checked before anything inside the message is parsed**
(`MoneyMedia`, `MoneyAction`, `MoneyMessage`, `StoryMedia`). A hidden message
becomes a bare service item: id, date, sender and `MessageFlag::ContentHidden`.
No media, text, price or images, and no view is built for it. Three places
ask `LoogriGram::HiddenContent()`, and all three are needed:

- `Element::isHidden()` — upstream's album machinery already collapses a
  hidden element to nothing: no gap, no placeholder.
- `History::computeChatListMessageFromLast` — otherwise the chat list row
  advertises a message that is not in the chat. It walks back to the newest
  one we display, so the chat does not even rise to the top.
- `System::skipNotification` — no toast for a message that is not there.

The birthday suggestion is hidden too: it is not money, but it used the gift
card to display itself. A chat theme change is shown unless the theme is a
collectible gift. **Known and accepted:** paid posts in channels vanish
without trace.

### Changed defaults

- Auto-download: photos and GIFs only, across all three categories. Voice
  and Music keep upstream values because the box does not expose them.
- Muted chats excluded from the unread badge (kept in folder counters);
  pinned-message notifications off. The other rows on that page are
  per-account or per-session server settings and cannot be defaulted here.

### Added

- **Videos the sender's app never finished play** (`1bc5a80195`,
  2027-01-02, the user's request; Android `c0202f972`; compile
  53280991894 green; not yet in a release). Telegram for Android can
  upload a video while still converting it: an `mdat` header without a
  size, no `moov`, and only the frames written by then. Nothing opens
  that, and what was never uploaded is not coming back, but the frames
  that did arrive are whole.
  - `media/streaming/unfinished_video.{h,cpp}` makes the missing index:
    it walks the data, finds the H.264 settings by trying which ones
    decode, and infers the timing. **Android has the same two files,
    byte for byte** (`TMessagesProj/jni`): change both. C++14 and
    libavcodec only, for that reason.
  - `File::Context::start()` calls `finishVideo()` when a file does not
    open, so the viewer, the chat and picture-in-picture all have it.
    The file itself is not changed: `read()` serves the real data header
    over the placeholder and the index after the last byte. So Save As
    still saves the broken file; Android finishes the file in place.
  - The size is in the message only: `PlaybackOptions::videoSize`, set
    by `Document::play`.
  - Refused: pictures stored out of order (B-frames), HEVC without an
    index, files over 256 MB.
  - How to test a change is in Android's `LOOGRIGRAM.md`, "Unfinished
    videos", with the bugs that make such files, which our Android app
    no longer has. Desktop sends videos unconverted.
- **Add to folder and Archive in a chat's own menu** (`6c0b050615`,
  2026-10-15, the user's request; Android `bd692a00`), **and for groups
  with topics** (`26e03b740a`; Android `c783e4b198`). `addFiling` adds the
  context menu's `addToggleFolder` and `addToggleArchive` for a chat that
  is in the chats list - an archived one is: `inChatList()` asks about the
  main list of whichever folder holds it. Three menus call it: the chat's
  (`fillHistoryActions`, before Export), a forum's topic list
  (`fillChatsListActions`, after video chat) and a topic's
  (`fillRepliesActions`). `filedHistory` names the chat they file: the
  key's history, nothing for a comment thread, and for a topic its chat
  only when that chat shows topics as tabs (`useSubsectionTabs`), since
  that view is the chat's own; topic context menus, tab menus and topic
  profiles still get neither. The items' own checks decide the rest: a
  folder must exist; Archive is never offered for the proxy channel, a
  community or a chat inside a collapsed one, nor for Saved Messages or
  service notifications unless already archived. **`addToggleArchive`
  must tolerate a null action:** `TopBarWidget`'s `hasTopicMenu` fills a
  topic's menu once with a callback that returns none, and `SetActionText`
  takes `not_null`.
- **Holding a sticker in a chat shows it enlarged** (`d03468a7ca`,
  2026-11-10, the user's request; Android `2a2765c1`). Upstream has it on
  neither client; the user took it for something the big-animation
  removal had taken. Holding the left button on a sticker opens the
  sticker panel's `MediaPreviewWidget` until release; clicking still
  opens the pack and right-clicking the message menu. `PressedSticker`
  (`history_view_cursor_state`) decides that a press is on a sticker: one
  drawn without a bubble, the point inside it, not blurred as sensitive,
  and the pressed link the sticker's own (none for one without a pack)
  rather than the corner reaction or reply button's. `HistoryInner` and
  `ListWidget` (topics, replies, the other sections) arm a
  `startDragTime()` timer, as `StickersListWidget` does, and cancel it on
  release, a cancelled mouse action, or moving far enough to drag or
  select. When the preview shows they cancel the press itself
  (unpressed, its empty text selection cleared), so the release, which
  `MainWindow`'s event filter turns into hiding the preview, opens,
  drags and selects nothing.
- **Pinned messages: a pill in place of the pinned bar** (`356cced1ab`,
  2026-11-11, the user's design; Android `ad9a129c`). The bar across
  the top - text, "Pinned message #2", list or close button, a bot's or
  call's button - is gone. `HistoryView::PinnedPill`
  (`history_view_pinned_bar.*`) floats on the scroll area at the top
  right, level with the floating date (`msgServiceMargin.top()`) at the
  corner buttons' right margin, drawn as a service bubble: the pin a
  pinned message wears (`history_pin`) and the count
  (`SharedMediaCountValue`, migrated chat included). It shows only with
  a count above zero, which arrives a beat after the pill. A click goes
  where the bar's did (`_pinnedTracker->currentMessageId()`, then
  `_pinnedClickedId`/`_minPinnedId` step it down and wrap); the bar had
  fetched the message to show its text, so the pill fetches it on the
  click when it is not loaded. Right click: "Hide pinned messages"
  (`Window::HidePinnedMessages`, the confirmed half of `HidePinnedBar`,
  at once and for anyone - `checkPinnedBarState` no longer skips the
  hidden id for those who can pin, which included both sides of every
  private chat) and "All pinned messages" (`PinnedMemento`). The pinned
  page's own "Don't show" button still confirms. `HistoryWidget` hosts
  it for chats, `TopControls` for topics and sublists; upstream's rule
  that a topic hid its bar while its pinned first message was in view
  went (Android's version of it too). `Filler::addPinnedMessages` puts
  "Pinned messages" in a chat's and a topic's ⋮ menu while
  `ResolveTopPinnedId` finds anything, so the page stays reachable after
  hiding. Removed with the bar: the right-click step forward,
  `PinnedBarContent`, `PinnedBarItemWithCustomButton`,
  `CreatePinnedBarCustomButton`, `HistoryInner::setShownPinned` (it
  only fed the bar's text to the translator), `PinnedTracker`'s
  `shownMessageId`/`reset`/`nextPinnedId`, `Ui::PinnedBar`'s right
  button, right clicks and context menu (a comment thread's root header
  is all that uses that bar now), and the list icon and its styles.
- **Join requests: a badge and a notification** (`698099a4e9`,
  2026-11-16, the user's request for both clients; Android `4de9981e`,
  `0ae4e573`, `6a5b4ae1`). Upstream already kept the waiting count on
  any loaded chat (`setPendingRequestsCount`), but only the chat's own
  requests bar showed it. `BadgesState` gains `requests`/`requestsMuted`:
  `History::chatListBadgesState` adds them to upstream's state, renamed
  `chatListUnreadBadgesState`, for a group or channel (not a community)
  whose count is above zero, muted with the chat or in a folder.
  `PaintBadges` draws `dialogsUnreadRequests` after the poll badge, at
  its size: `dialogs_chatlist_requests.svg`, a person and a plus (the
  path Android draws), in `historyPeer2NameFg` green. A `PendingRequests`
  peer update refreshes the row (`InnerWidget`'s name/photo
  subscription). The live `updatePendingJoinRequests` notifies when the
  count rises: `System::showJoinRequests` flashes, plays the default
  sound and shows the toast, the requests bar's strings
  (`lng_group_requests_pending_user` for one with a known name,
  `lng_group_requests_pending` otherwise), nothing while the chat is open
  in an active window, and a muted chat too. A join request has no item,
  so `Manager` gained `doShowJoinRequests`: `NativeManager` builds the
  toast with no item id (no reply or mark-as-read, a click opens the
  chat at its unread), and the default popups queue a line of text
  (`QueuedNotification`/`Notification` `text`) shown in place of a
  message's. `Api::Updates::refreshPendingJoinRequests` re-reads the
  count with `messages.getChatInviteImporters` (requested, newest three,
  as full info gives) for every chat we can approve requests in
  (`canHaveInviteLink`, member, not a community or channel DMs), one
  request at a time, after each `getDifference` and once the chats list
  loads (`ApiWrap::dialogsLoadFinish`; `Api::Updates` is built before
  `Data::Session`, so it cannot subscribe itself), each chat at most
  every ten minutes; a refresh never notifies, and a chat we can no
  longer approve in loses its count. **Presumed working, not tested**
  (2026-11-16): no join request has come in since it shipped, on either
  client; fix it if one shows a problem.
- **The emoji button at the left, before the attach button**
  (`e12d36244a`, 2027-01-01, the user's request: "same as in Android";
  released in `g0bece58`). Android has it natively, with the attach button
  moved beside it in its `2735595d`, so nothing is owed there. The row is
  the bot's menu button, emoji, attach, send-as, the field, then the
  optional buttons and send, in `HistoryWidget::moveFieldControls` and
  `ComposeControls::updateControlsGeometry` (topics, replies, scheduled,
  welcome messages). The send-as avatar stays where desktop has it, right
  before the field; Android puts it first. What the move brought along:
  - **A bot's open keyboard no longer hides the button.** Upstream put
    the button hiding the keyboard in its place, and in a private chat
    with a persistent keyboard left that place empty. The two keyboard
    buttons now share one place beside send
    (`HistoryWidget::keyboardToggleShown()`).
  - **The panel opens at the left edge**, from its bottom left corner. It
    opens on hover and hides when the cursor leaves the button, so it has
    to be right above it. Its minimum height is half of upstream's, the
    boxes' value, to fit above an open bot keyboard in a small window.
    That is set by the two callers and not in `TabbedPanel`, whose
    minimum the poll menu's sticker panel uses as its fixed height.
  - **The attach menu follows the attach button**, kept inside the chat's
    right edge. At x = 0 it ended short of the button beside a wide bot
    menu button, and it hides as soon as the cursor leaves that. It also
    raises itself when it shows: the emoji panel does, and may still be
    hiding over it.
  - `ComposeControls`' `fieldLeft` style is gone, `historyAttachEmoji`'s
    background is transparent, and the theme preview
    (`window_theme_preview.cpp`) draws the new order.

### Our own updater

`core/loogrigram_update.cpp`, started once per launch from `Application::run()`:
it checks ten seconds in and then every hour while the app runs (since
`00e97cf4bb`, as Android does on each return to the app), skipping a tick
while a check or download is under way and stopping at Ready.
It publishes its state — None, Checking, Downloading, Ready, plus progress —
and the main menu row follows it: the label changes and a ring fills around
the icon. Ready is terminal and the row then offers the restart. The asset's
size can be unknown until the redirect resolves, so the label drops the
percentage rather than claiming 0%. It reads **our** GitHub releases, never
Telegram, with an anonymous GET that carries nothing about the account.

- **Every "Update" button runs it** (the user's decision for both clients,
  2026-12-23; `2ba51e794e`). `Core::UpdateApplication()`, behind the Update
  buttons of messages and parts of messages this version can't show, the
  box for a link the server marks `update_app`, and the login, Passport and
  cloud password "out of date" boxes, opened desktop.telegram.org. It now
  calls `CheckForUpdatesNow()`, which took over the row's Ready branch, so
  any of them restarts into a build already installed. Instant View's
  unsupported-part button, which upstream never handled, goes there too;
  its toasts land in the main window, not over Instant View. Telegram's own
  update UI (the chat list's and intro's Update bars, the Advanced section)
  sits behind `!UpdaterDisabled()` and never shows, nor does the crash
  window's "get the latest official version", crash reports being compiled
  out.
- **Releases, not artifacts.** Downloading an Actions artifact needs an
  authenticated token even on a public repo. Release assets are a plain
  anonymous HTTPS GET. CI publishes one on every `mode=build` +
  `config=Release` run that succeeds.
- **The version is the commit.** CI stamps the short sha into
  `core/loogrigram_build_tag.h` and tags the release with the same value; the
  updater compares the two as strings. Only `loogrigram_update.cpp` includes
  that header, so the stamp costs one object per build.
- **A running exe can be renamed, but not deleted or overwritten.** Measured:
  rename succeeded with the process live, writing a new file at the freed path
  succeeded, deleting the running image failed with access denied. So the swap
  writes `.new`, moves the running binary to `.previous`, and moves `.new` into
  place.
- **Use `Core::RestartAfterUpdate()`, not `Core::Restart()`.** `Restart()`
  sets `RestartingToSettings` (the new instance opens Settings) and inherits
  `-startintray` / `-autostart`, either of which hides the new window.
  `RestartAfterUpdate` sets `RestartingAfterUpdate`, and `launcher_win.cpp`
  drops both arguments when it sees it. Don't clear the stored
  `StartMinimized` instead: that overwrites the user's choice.
- **A locally built binary never updates itself.** The committed tag is
  `"dev"`, which matches no release, and the updater refuses to run unless the
  tag looks real.
- **Testing the updater needs two builds and a commit held back**: the fix
  lives in the build *doing* the restarting. Install a baseline by hand, then
  push a visibly different commit and let it update.
- **The asset is gzipped**: 220MB raw, 71MB gzip, 57MB xz. gzip wins because
  zlib already decodes gzip streams in the tree, so it cost about thirty lines.
- **Why not update only our code, not Qt?** Static linking: the linker keeps
  only referenced objects (`/OPT:REF`) and lays them out among ours, so
  identical Qt code lands at different offsets whenever our code changes.
  Splitting it means dynamic linking of every dependency plus Telegram's
  packed-archive `Updater.exe` design, reinvented. The `Report size
  composition.` CI step ranks the static libs if anyone wants to price it.
  The bulk is `tg_owt` (WebRTC, 275MB archive), not Qt.
- **Deltas** were considered and not done: executables delta poorly because
  relinking shifts every address, and a corrupt patch still passes the `MZ`
  check.
- **Trust is GitHub over TLS**, deliberately — no signature check. Whoever
  controls the GitHub account can push a binary this machine will run. The
  size and `MZ` checks only stop an error page being installed as the program.

### Branding

`AppName`/`AppFile` = `LoogriGram` in `core/version.h` (`AppName` is what
`psAppDataPath()` appends to `%APPDATA%`). Fresh `AppId` GUID, so registry
entries cannot collide. `CompanyName` is `LoogriMedia`. The main menu keeps a
"Based on Telegram Desktop" attribution link, which the API Terms want anyway.
The Windows Startup shortcut reads "LoogriGram autorun link".

Since 2026-10-04 (`4a57609593`) the window title falls back to `AppName`,
not "Telegram", with no chat open (the API Terms want "Telegram" out of the
app title), and so do the crash window and the local automation prompt. The
Start menu shortcut is `AppName + ".lnk"`; Windows takes the name it shows
on notifications from it. It was "Telegram.lnk", which also got recreated
over an official client's own shortcut of that name. An old "Telegram.lnk"
that starts this exe is removed. The round-video encoder's TELEGRAM mark,
drawn outside the visible circle, stays: a LOOGRIGRAM one would single out
videos sent from this fork.

`tg://` and `tonsite://` are registered under our own names since
`4666eabcc8` (2026-12-07): ProgIDs `loogrigram.tg` / `loogrigram.tonsite`
and `Software\LoogriGram\Capabilities`. Upstream's `tdesktop.*` and
`Software\TelegramDesktop` (the Qt application name, which stays
upstream's) are the official client's too, so whichever registered last
owned both: tg:// links opened the portable official client, and Windows'
default apps listed LoogriGram only as a second name for its entry.
`run()` now registers on every launch, not when `AppVersion` grows,
which our updates never do; lib_base rewrites only values that differ. A
handler picked in Windows' default apps (UserChoice) still wins, and the
experimental "Skip URL scheme register" turns the per-launch claim off.
The official client's keys are left alone. Android has no counterpart to
make: its manifest declares `tg`, and the OS asks which app to use when
another one declares it too.

Four files carry the artwork, all ours:

| File | Used for |
|---|---|
| `Resources/art/icon256.ico` | exe, taskbar, Alt-Tab — via `Telegram.rc` |
| `Resources/art/logo_256.png` | tray and window icon — `Window::Logo()` |
| `Resources/art/logo_256_no_margin.png` | small tray sizes, **and the Saved Messages avatar** |
| `Resources/icons/tray_monochrome.svg` | dark-mode monochrome tray — the only vector |

The `.ico` is hand-packed by a stdlib-only script (Pillow is not installed):
16/20/24/32/48/64 as 32bpp BMP and 128/256 as PNG, downscaled by
area-averaging on premultiplied alpha. Upstream shipped only 16/24/32/48/256,
which is why it softened in Alt-Tab. Our artwork and upstream's originals are
in `C:\LoogriProjects\LoogriGram\branding\`, outside the checkout. The
official portable client, for comparing behaviour, is in
`C:\LoogriProjects\TelegramOfficial\`.

If the taskbar or Start Menu shows upstream's plane, it is the Windows shell
icon cache, not the binary: the exe has exactly one icon group, byte-identical
to ours. Clearing Explorer's cache fixed the taskbar; the Start Menu keeps its
own.

### Our strings

Our strings live in `core/loogrigram_lang.cpp` as accessors (`GhostMode()`,
the updater row, `TranscribeTrialsOver`, `PaidMessagesLocked`, the pinned
messages pill's three, and the contacts removal's `DeleteAllContacts`,
`DeleteAllContactsText`, `PrivacyPhoneNobodyFinds` and `PrivateChats`),
never as `lang.strings` keys — see "Never add or remove keys in
`lang.strings`". Keys a removal leaves unused stay put (`lng_pinned_previous`
did, and the contacts removal's dozens), so no salt is raised for them.

---

## Open and known

- **Rebasing onto upstream will conflict widely.** Removing macOS and Linux
  touched 272 files, the money and story removals far more. Take ours for
  anything deleted, and expect to re-resolve `#ifdef` chains by hand.

---

## Building

Manual dispatch only — a push never triggers a build. Build from `patches`:

```
gh workflow run "Windows." --repo romanimpair-jpg/LoogriGram-Desktop \
  --ref patches -f mode=build -f config=Release
```

`mode`: `validate` (config + secrets only, ~3 min) · `cache` (also builds
dependencies) · `compile` (compiles and links as a check, publishes
nothing) · `build` (everything, publishes a release). `config`:
`Release` is what we ship; `Debug` exists but is unused. Credentials are
Actions secrets `TG_API_ID` / `TG_API_HASH`; one api_id serves both
platforms, since my.telegram.org allows only one per phone number.

**A `build` + `Release` run publishes a release**, and the installed app
offers it as an update on its next launch. That is why every dispatch is
asked about first. A failed build publishes nothing.

**`compile` tells whether a change builds, without publishing it**
(2027-01-01, `ef96151188`, the user's request, "as with the android").
Like Android's it needs no asking first: run it on a change, and before
asking for a full build. Use `config=Release`; the build store holds
nothing of a Debug build.

- It runs the same build command as `build` on the newest stored tree and
  saves its own, so a full build right after it compiles one object, the
  build tag's, and links: 53121782629 took 24 minutes.
- It links the executable too, then deletes it: a deleted function that
  something still calls fails only there. That link is without debug info,
  through `_LINK_=/DEBUG:NONE`, which link.exe appends to its command line.
  ninja's command stays the same and nothing else is linked with debug
  info, so the saved tree is the one a build would leave.
- It skips the disk clean-up, which makes room for the page file of the
  link with debug info.
- First run, 53118327059: 192 objects in 14 minutes, the link 5.5 (7-10
  with debug info), 29.5 in all, 10 of them setting up and saving. A moved
  library pin takes far longer: it dates that whole submodule now, and
  lib_ui's recompiled about 1,350 objects in 47-76 minutes.

The workflow file must also *exist* on `dev` for `workflow_dispatch` to work,
but a run uses the file from `--ref`, so CI changes go only to `patches`.
`dev`'s copy of `win.yml` has been hundreds of lines behind for a long time.

To install a build by hand, **replace only `app\LoogriGram.exe`**. tdesktop
keeps its profile beside the executable, so `app\tdata\` holds the session,
settings and ghost-mode state. A copy run from anywhere else silently creates
a second, empty profile, which looks exactly like being logged out.

### Frozen dependencies

The rule: dependencies stay at the versions the last good build used and
change only on purpose, with the whole package - never by following
upstream. Upstream's msys64 stage pinned its installer and then ran `pacman
-Syu`, which installs whatever MSYS2 serves that day; the build only stayed
the same while the Actions caches lived, and GitHub evicts any unused for 7
days. So, since `dd0ea5658d`:

- **MSYS2:** `prepare.py`'s msys64 stage installs exactly the 79 packages
  the last good dependency build installed (run 34206584631, 2026-09-08,
  read from its log) - 6 core, then 73 - from the pre-release
  `deps-msys2-20260908` (one tar, checked against a fixed SHA-256 in
  `prepare.py`; pacman verifies each package's signature). No `-Syu`.
- **Built trees:** in the build store, which never expires (see "The build
  store"). `deps-trees`, the copy a manual `cache` run refreshed
  (2026-10-15), was deleted on 2026-10-18: nothing read it, and its trees
  were built for the old C: location, so prepare.py would have rebuilt them.
- The store and `deps-msys2-20260908` are pre-releases with
  `--latest=false`; the in-app updater reads `/releases/latest` and never
  sees them.
- **Changed on purpose for security (2026-12-09, `d536700dd5`)**, the user's
  call: OpenSSL 3.2.1 -> 3.5.10, FFmpeg n6.1.6 -> n6.1.7, libheif 1.23.1 ->
  1.23.7, libde265 1.1.1 -> 1.1.3, lcms2 2.16 -> 2.20, libjxl's brotli
  1.2.0 -> 1.2.1 (its submodules are no longer shallow for it). The patches
  stage stays at `c2cc44f` and overlays exactly two things from later
  revisions: `libvpx/` from `4f7bfe7` (0007-0013, for our libvpx 1.14.1) and
  qtbase_5.15.19 0048-0051 from `8b1791a`, the last revision with Qt 5
  patches - not the rest of that revision, which carried unrelated Qt
  changes. Each set was checked to apply to its exact sources, and
  `ffmpeg.patch` applies unchanged to n6.1.7. `prepare.py` had no
  cross-stage dependencies then: tg_owt was not rebuilt, and relied on
  OpenSSL keeping 3.x ABI-compatible, as upstream did. Since FFmpeg
  n8.1.4 (below) tg_owt depends on the ffmpeg stage's key.
- **FFmpeg n6.1.7 -> n8.1.4** (2026-12-16, the user's call; the version
  Android's prebuilts and upstream tdesktop ship), pinned to `b591b1fc`.
  The app's calls need no change - nothing 8.1 removed is used, the
  write-callback const and `swr_convert` signatures already compile both
  ways - and upstream's own move changed only build files. The patches
  stage overlays from `76c76d4` the five FFmpeg fixes no release has yet,
  the same set Android applies: 0002 (MOV pssh in linear time), 0014
  (Vorbis extradata once, CVE-2026-125224), 0028 (HEVC slices of a
  non-current picture), 0029 (MOV IAMF index copy) and 0030 (H.264
  overlapping slices); not 0018, an ARM configure change that conflicts
  with the frozen `ffmpeg.patch`. Configure gets `--disable-iamf
  --disable-d3d12va` through `ARCH_PARAM` (the frozen script's only way in;
  it is unquoted there and x64 sets no `--arch`), which keeps 6.1.7's
  feature set: 8.1 switches IAMF on by default and pulls it into the MOV
  demuxer, and adds D3D12VA to the hardware autodetect. Two traps the move
  carries, both handled in the same commit: **8.1's MSVC build names the
  libraries `avcodec.lib` etc.** (FFmpeg `8eca3fa619`) while the pinned
  cmake_helpers links `libavcodec.a` - the stage renames the six back
  (upstream changed cmake_helpers instead, `6ba41de7`, a pin we do not
  take); and **tg_owt compiles its H.264 decoder against these headers**
  while its key ignored them - `AVFrame`'s layout changed, so a stale
  tg_owt would link cleanly and write at 6.1's offsets in every H.264
  call; `depends:cache_keys/ffmpeg` on the tg_owt stage now rebuilds it
  (about 27 minutes) whenever FFmpeg changes. Visible: xHE-AAC audio
  plays; damaged files may fail differently.
  **51 fixes since 2026-12-21** (the upstream security review, hardening
  part 12): the patches stage takes `ffmpeg/` from `cd9c278` but its 0018,
  which adds 0031-0073 to the five, and the ffmpeg stage applies the folder
  in name order, then FFmpeg's own release/8.1 commits `920c1c4348` (ALAC
  sample rate), `6aa0762472` (HEVC VPS layer id) and `e1ffaa8dc5` (HEVC
  collocated motion field) - upstream builds this same commit without
  them. Each set was tested on n8.1.4 in both clients' orders. Nothing
  changes for valid files; HEVC current picture referencing (screen
  content coding, which cameras don't produce) is refused in software, as
  FFmpeg itself decided (`16d32b4996`). The next build rebuilds the
  patches, ffmpeg and tg_owt stages, not Qt. Android carries the same 51.
- **Qt 5.15.19 -> Qt 6.12.1** (2026-12-16, `d1f4a6ce89`, the user's
  attempt, released as `g515799d` - see "Qt 5, not Qt 6"), the version upstream pins since 7.5.2.
  `qt_version.py` picks it alone (no `qt6` argument, no `qt` matrix
  dimension); the patches stage overlays `qtbase_6.12.1` and
  `qtsvg_6.12.1` from `9fe617a`, upstream's pin, with `qtbase_6.12.1/0005`
  from `9750a87` (`9fe617a`'s copy applies only on the Windows 7 tree); all
  94 apply to stock 6.12.1 in name order (tested: 28+4 clean, 61+1 with
  offsets). The Qt stage follows upstream's Windows part minus ANGLE:
  name-ordered patch loops for qtbase and qtsvg, `-no-openssl` (Qt's TLS
  through the Schannel plugin). The Qt 5 stage, its 5.15.19 overlay
  (0048-0051, qtsvg 0001 - in Qt 6.12.1 or carried as 0067 and qtsvg 0002)
  and `tg_angle` are gone: for Qt 6, `cmake/external/qt` links dxguid,
  DXGI and D3D9/11/12 itself, so nothing needs external_angle.
  `OUT_CACHE_SALT` 7 -> 8. The first build rebuilds the patches and Qt
  stages and the whole app; `qt-Release` keeps the Qt 5 folders beside
  6.12.1 until Qt 6 is proven, so a rollback recompiles only the app.
- **tg_owt `89df288` -> `a9d098a`** (2026-12-09, `3c6ba7ff72`), on purpose for
  security: upstream's last tg_owt before WebRTC M159, so the same WebRTC
  with 18 security fixes on top. No submodule of it moved. **Our own
  patches on top since 2026-12-25** (`ac658b1473`): tg_owt is not forked,
  so fixes it lacks live in `Telegram/build/prepare/tg_owt_patches/` as
  `.diff` files (LF by `.gitattributes`; `git apply` normalizes the
  target's line endings itself), applied after the checkout in name
  order. The stage `depends:` on them by content, so adding or changing
  one rebuilds tg_owt (about 27 minutes). 0001 STUN integrity, 0002
  corrupted VP8 frames; Android's WebRTC carries the same two edits, and
  the diffs were generated from them.

- **Everything else** (`eb81ed044d`, 2026-10-04), read from the logs of
  34206584631 and of `g7b24c5a` (run 35459450326): `runs-on:
  windows-2025-vs2026`, not `windows-latest`; every action, Eden-CI's
  `msvc-dev-cmd` included (it was the branch `master`), by commit SHA;
  Python 3.12.10 through `setup-python`, not the image's; the python stage's
  `pip install` at exact versions; NuGet v7.9.0 against a fixed SHA-256, and
  CMake pointed at it with `NUGET_EXE` (`nuget.cmake` searched PATH first,
  so every earlier build took the image's copy); `lzma` and
  `gas-preprocessor`, which cloned `master`, checked out at fixed commits.
  The rest of `prepare.py` was audited: every Windows stage clones a tag or
  checks out a commit.

A hosted image's build cannot be pinned, only its label; `validate` prints
the one a run got. The same goes for the image's VS: the toolset is pinned
to 14.44, the rest of the installation is the image's.

Run 37158363951 (2026-10-04) rebuilt every library after the caches were
evicted, and is the last good dependency build now: its python stage got
meson 1.12.1, which is the pin since `73faf2f20d`.

- **The image's own tools** (`028979d4ce`, 2026-10-04, the user's "pin
  everything"): "Pinned tools." fetches CMake 4.4.3, Ninja 1.13.2,
  Strawberry Perl 5.42.0.1 (`perl\`, and from `c\bin\` only the `ccache`
  meson wraps compilers in, with its five DLLs - trap 12), MinGit
  2.55.0.windows.5 and GitHub CLI 2.101.0 - the
  versions 37158363951 used - checks each against the SHA-256 GitHub records
  for the asset and puts it first on PATH; "Check the pinned tools." stops
  the run if any resolves elsewhere after vcvars. Python: CMake's FindPython
  ignores PATH and takes the newest Python it can find (3.14.7 for
  `tg_angle`, `tg_owt`, `ada`), so setup-python installs 3.14.7 and 3.12.10
  and "Only the pinned Pythons." deletes every other version from the tool
  cache. "NuGet sources." runs the frozen `nuget.exe`, just before the app
  build. Validate run 37197839493 confirmed all of it; the steps cost ~30s.
  zstd 1.5.7 joined them for the build store (2026-10-17; GitHub records no
  checksum for that asset, so its pin is the SHA-256 of the file as
  downloaded). Each tool now comes from the store's mirror first, checked
  against the same SHA-256, and from upstream only when missing there.

Left to the image because they cannot be pinned: Windows, PowerShell, the
Git Bash that `shell: bash` steps run in, and Visual Studio beyond its
pinned 14.44 toolset and the SDK version.

### The build store

The workflow's only cache (2026-10-17, `945a98d8cc`), because GitHub evicts
an Actions cache unused for seven days and that twice cost a full library
rebuild; the user's rule is that builds must not depend on that.
`.github/scripts/build_store.py` keeps entries as the assets of one
pre-release, `build-store`: per version, a zstd tar split under the 2 GiB
asset limit, and in `manifest.json` each part's size and SHA-256, the commit
and run, a fingerprint of the files and the machine. Two versions of each
entry are kept; a restore falls back to the older when the newer fails its
checksums.

| Entry | Holds | Saved |
|---|---|---|
| `thirdparty` | `ThirdParty/` | after the clean-up, if changed |
| `libraries-Release` | `Libraries/win64` without Qt | after the clean-up, if changed |
| `qt-Release` | the Qt directories and their keys | after the clean-up, if changed |
| `out-Release` | `tg/out` | after every successful build or compile, last |
| `tool-*` | the pinned tools' zips, as they are | when one came from upstream |

- **It behaves as the Actions caches did**: restore the newest, let
  prepare.py rebuild the stages whose keys changed, save back what changed.
  A dependency bump rebuilds what depends on it and uploads that entry;
  nothing else uploads.
- **"Changed" is a fingerprint**: path, size and whole-second mtime of each
  file; prepare.py's key files by content (gas-preprocessor is rebuilt to
  the same key on every run, its only file deleted by the clean-up);
  symlinks by target (tar cannot give a symlink back its mtime on Windows,
  and libjxl's checkout holds 13).
- **The build tree** is restored only under the same `OUT_CACHE_SALT`, and
  only if it was built against library versions no newer than the run
  restored - it records them (`built_against`); restored library files
  older than its objects would make ninja keep objects compiled against
  something else. It no longer depends on `prepare.py`'s hash: ninja
  recompiles what includes a rebuilt library, whose files are newer.
- **Machine state** per version: image, MSVC and SDK, cmake, ninja, perl,
  python, git, gh, tar, zstd, and since 2026-12-07 the compiler's own
  banner (`cl`): image 20261129 serviced the pinned 14.44.35207 toolset in
  place, the folder name stayed, and every precompiled header in the
  stored tree failed with C1853 (run 47796912065; salt raised to 7). A restore reports compiler, SDK and build-tool
  differences as warnings, the rest as notices, and goes on - the user's
  rule: a failed build then says where to look, a good one needs nothing.
  "Choose the compiler and SDK." likewise warns and takes the image's own
  when MSVC 14.44 or the pinned SDK is missing.
- **Moving the build root rebuilds every library**: prepare.py keys every
  stage on its real path (the move to D:, 2026-10-16).
- `dry_run` builds from the store, says what it would save, and saves and
  publishes nothing. Validate mode makes a small round trip through the
  store - through a symlinked root, with a symlink, and unchanged after
  restoring.
- Measured: build #1 (39026350165, empty store) saved the libraries in ~2
  minutes (3.6 GB to 550 MB, Qt 2.0 GB to 382 MB, ThirdParty 440 to
  141 MB) and the 22.6 GB tree as 2.2 GB in under 3; rehearsal 39079215620
  restored all four in ~3 minutes, skipped 31 of 32 stages, compiled one
  object and finished in 23 minutes.

What it ran into:

- **bsdtar refuses to extract through a symlink**, and `C:\b` is one
  ("Cannot extract through symlink \\?\C:\b"). The script works on the
  root's real path. The first rehearsal (39048108184) restored nothing and
  rebuilt everything - green, since the fallback worked - so a restore
  error now fails its step (which is continue-on-error).
- **A native program's `tar` is System32's bsdtar**: CreateProcess searches
  System32 before PATH. Packing and unpacking both use it.
- **Git Bash puts its own git and perl first on PATH**, so the steps that
  record the machine run in pwsh (build #1's entries recorded perl 5.42.3
  and git 2.56, Git Bash's, not the pinned 5.42.0 and 2.55).
- **Git Bash rewrites an argument like `/d` to `D:/`** before a native
  command sees it: `MSYS_NO_PATHCONV=1 cmd /c mklink /d ...`.

### The incremental build tree

A full compile is ~2 hours for 2157 objects; with a warm tree cache a
change to a widely included header took 46 minutes, and the full rebuilds
after a cache reset ran 75-95.

ninja decides what to rebuild from mtimes, and a fresh checkout stamps every
file now, so a restored `out/` always looks stale. **`out/` records the commit
it was last built from** in `.loogrigram-build-base`, written only after a
compile that succeeded, and "Age sources against the cached build tree" diffs
the checkout against it: changed files are dated now, everything else
2000-01-01. No marker means dating everything now. A submodule bump shows up
as that path in the diff, so it needs no salt bump.

**Only a successful build's or compile's tree is saved** (2026-09-19;
`compile` mode, which runs the same command, since 2027-01-01). Saving after a
failure, so the next run could reuse its objects, didn't pay: fix commits
touch widely included headers, so the next run took 59-74 minutes anyway,
while the 8-18 minute upload (once 56) held back the log needed to fix the
failure. The build store keeps the newest two trees.

**`OUT_CACHE_SALT`** decides which stored trees may be used; raising it
throws every tree away. Raise it when a change can't be seen by the diff —
adding or removing `lang.strings` keys is the known case.

#### Two bugs from one cause: source that never reached the binary

`g2533f37` shipped upstream's artwork *and* went on painting the emoji status
beside message authors, from a tree where both had been fixed for hours. The
cause was the incremental build, not the code.

A rebase on 2026-09-14 stamped three commits `13:34:59Z`. The run that built
the commit *before* them finished at `14:12Z` and cached its tree. The next
run dated the three commits' files by git — and every one looked older than
objects built from the previous content, so ninja reused them.

**A git date and an object's mtime are different clocks measuring different
things**, and a commit's date can precede a build that did not contain it.
That is why the ageing step compares commits, not dates. **If a binary ever
disagrees with the source again, suspect this before the code.** Searching the
exe for an asset's bytes settles the artwork half in a minute.

### Qt 5, not Qt 6 — the white flash was the build

Three sessions went into a white flash in the media viewer on the assumption
it was our drawing. **We were building Qt 6 and the official client ships
Qt 5**, and the two use different renderers:

```
Qt 6  ->  no ANGLE  ->  QRhi/D3D11  ->  media_view_overlay_rhi.cpp   -> flashes
Qt 5  ->  ANGLE     ->  OpenGL      ->  media_view_overlay_opengl.cpp -> does not
```

`DESKTOP_APP_USE_ANGLE` is defined only for `QT_VERSION < 6`, so the Qt
version silently picks the viewer implementation. Upstream builds x64 twice,
and the Qt 5 variant is what ships; our trimmed matrix had kept the wrong one.

**The official client is a fact you can check in ten minutes:** run the
portable build and read its `log.txt` (`Renderer: [OpenGL] (Window)`, `Using
DirectX compiler`). All three earlier sessions theorised instead.

**Since 2026-10 the fact changed** (the Qt 6 review, 2026-12-16): upstream
made Qt 6 the Windows default in 7.3.2 (20 Oct, `0e99c16b26`), deleted
Qt 5 from its build on 19 Nov (`38e42cc143`), and pins Qt 6.12.1 since
7.5.2. lib_ui's `use-qt-rhi` defaults on, so the official x64 client
draws the main window and the media viewer through QRhi/Direct3D 11 - the
path that flashed for us. Upstream put ANGLE back into Qt 6 for x86/x64
(the qt6_windows7 series), but only as the fallback and behind an
experimental "Force ANGLE renderer". No upstream commit names the flash;
what probably fixes it is `qtbase_6.12.1/0054` (desktop-app/patches
`0120472`, 15 Oct): a translucent Direct3D top-level window presents
through DirectComposition and never draws its redirection surface, so
GDI's fills there showed through alpha - it creates such windows with
`WS_EX_NOREDIRECTIONBITMAP`. Our viewer is exactly that window
(`media_view_overlay_widget.cpp:944-945`, translucent; frameless only on
macOS). It fits all three observations: white on a transparent clear,
black on a black clear, white on the first open. Inference, not proof.

**Attempt 1 (2026-12-16): Qt 6.12.1 on the RHI route**, no ANGLE, with
upstream's 6.12.1 patches (0054, 0053, 0056 and the RHI recovery ones
included) and four lib_ui RHI fixes. The test, on the user's PC, from a
build that publishes nothing (`mode=build`, `dry_run=true`, its exe in the
run's artifacts; it keeps its own `tdata` beside it, so it means a second
login): `log.txt` should show `RHI: Probe backend=D3D11 ... software=no`
and `QRhi: Surface backend=D3D11`; then at least five launches, each first
opening a photo from a chat (once a video, once fullscreen), recorded with
Win+Alt+R at 60 fps and stepped through frame by frame - a one-frame flash
is easy to miss by eye. The "Viewer Trace" lines (`media_view_overlay_
widget.cpp:4330`, `:5503`) log the first four frames. The ladder if it
flashes: (2) Experimental settings, "Use Qt RHI renderer" off (visible on
Windows since lib_ui `e320b9fa`) - no rebuild, the main window then draws
on the CPU and the viewer on desktop OpenGL; (3) the ANGLE route -
qt6_windows7 `1cfa76d`, tg_angle back, cmake_helpers `ff06ba9`/`c90e6a1`
(a sixth fork), lib_ui `11186e8d`/`1144af9d`/`a0a6b50f` and "Force ANGLE"
on by default, which puts us off the official path again; (4) roll back to
Qt 5.15.19 (revert `d1f4a6ce89`; the store still holds the Qt 5 folders,
saved beside 6.12.1 in `qt-Release`) and record Qt 6 as "not feasible
yet". **Result, 2026-12-17: passed.** Test build 50014400295 (`f1f350e9e2`,
dry run) on the user's PC, NVIDIA RTX 3080: `RHI: Probe backend=D3D11
device=NVIDIA GeForce RTX 3080 software=no`, `Renderer: [QRhi] (Window)`;
the viewer opened several times through RHI (`Viewer Trace: rhi render`,
opaque from its first paint) and the user saw no white flash, so the
ladder stopped at step 1 and Qt 6 shipped: `g515799d` (full build
50121147985, green, 2026-12-17). The log also shows Qt's `Failed to create a
precise timer ... downgrading to a coarse one` (multimedia timers refused;
upstream's 0005 timer patch, identical to ours, kills them later, which
can reach Windows' per-process limit - upstream ships the same, harmless)
and one `QObject::connect(QWindow, Unknown): invalid nullptr parameter` at
startup (Qt warnings reach log.txt only since `461159a703`, so whether it
is new is unknown). The latter, one per window, was upstream's: lib_ui's
`WindowHelper::init()` connected `windowStateChanged` on a `windowHandle()`
that is still null in the helper's constructor, so its state handler
(un-maximizing fixed-size windows, translucent windows' corner rounding)
never ran. Fixed 2026-12-25 in lib_ui `6a0a3074` (pinned in
`0a30e16e9a`, released in `g80a7470`): connected from `winIdValue()` once the native
window exists. The precise-timer warnings came in bursts (475 in three
seconds of scrolling on 2026-12-25): `HistoryWidget::skipItemRepaint()`
re-armed one timer on every skipped repaint, each re-arm a new multimedia
timer that 0005 frees an interval late, until the pool (about 16) ran out
(Qt 6.12.1 only added the warning; 5.15 and the official client did the
same silently). Fixed in `1839aa749e` (released in `g80a7470`): armed only when not
already running. Owed after the pass and **ported 2026-12-23** in
`45c4efff2b`, released in `g8a24b57`: upstream `db28630f6e` (RHI renderers recover
after resource creation fails - each buffer, texture, sampler, binding set
and pipeline is checked, a failure leaves the renderer uninitialized, and
the next frame initializes it again). The viewer's 11 rejecting hunks went
in by hand: those for the live video stream, the text recognition overlay
and the story siblings had nothing to apply to, and our one image texture
takes the cache-key fix upstream gives its three. PiP, 1:1 call video, the
group call viewport and Thanos took theirs whole; `premium_coin_renderer`
and `premium_star_renderer` are deleted here. Not taken: its
`calls_group_viewport.{cpp,h}` hunks, which touch only the viewport's
borrowed-surface mode - dead code here, as its one user, the viewer's
live video stream, went with the story viewer (`6b136aeeae`); that mode
and `PanelMode::VideoStream` were then deleted (`63016cad0e`, see
"Removed": Stories). Its lib_ui half needed nothing: upstream's pin move
(`2f291335` -> `bb2bfff3`) brings `18cab49d` and `bb2bfff3`, already ours
as `85ca8c7f` and `ea45b82a` (pinned in `d20a8fdb06`), so the pin stayed
`11a8ee43` (it moved later that day, to `90ac6d99` and then `63f691b6` -
"Our library forks").
Found on the way and **ported the same day** in `23a6710c50`,
released in `g8a24b57`: the Thanos delete effect, RHI-only and so live only since
Qt 6, lacked upstream `f0aa39cb1c` (a failed effect turns itself off for
the session and stops the deleted messages' collapse animation) and the
Thanos half of `34a86ed1a5` (R32F state textures, for D3D11 GPUs that
cannot load and store four-channel images). By hand: `f0aa39cb1c`'s
`thanos_effect.cpp`, as our `#if` lines lack
`DESKTOP_APP_DISABLE_PRIVATE_QT_API` (its failure check sits inside the
Qt version check, where upstream's later `d37ec75bfd` puts it), and
`34a86ed1a5`'s renderer, around the `db28630f6e` checks; its 3D diamond,
star and premium top bar hunks have no files here. Upstream's later
collapse fixes `a63635fe9f` and `0efecd176a` (2026-10-28) are not in the
tree either and were not looked at.

### CI lessons that cost real time

Each of these burned at least one multi-hour build.

1. **GitHub caches are branch-scoped** - a run restored caches only from its
   own branch or `dev`, so a side branch paid the full ~2h library build.
   The build store is not: every branch restores the same entries, and a
   side branch's normal build saves into them too, so build one with
   `dry_run`.
2. **`cd` does not switch drives in cmd.** `TBUILD` is `C:\b` while steps start
   on the `D:` workspace, so `configure.bat` is silently not found. Use `cd /d`.
3. **MAX_PATH.** The deepest object paths plus the workspace prefix came to 262,
   surfacing as `C1083` with an *empty* filename. Fixed by building through the
   short `C:\b` alias. Shortening the repo directory alone achieves nothing:
   CMake swaps in a longer out-of-tree form depending on prefix length.
4. **`actions/cache` paths had to stay inside the workspace**, or the cache
   missed silently, which is why `CACHE_ROOT` exists. The build store works
   under the real path of `TBUILD` instead.
5. **Debug info is all-or-nothing.** Strip `/Zi` *and* pass an empty
   `CMAKE_MSVC_DEBUG_INFORMATION_FORMAT`, or it fails `C1083` or `LNK1201`.
   The two targets holding our own code set it back per target, which is what
   makes crash dumps readable; the PDB is moved out of `out/` before saving.
6. **kimageformats is the only target that links `libdav1d.a`**, while ffmpeg
   references dav1d regardless, so `libdav1d.a` is passed to the linker
   explicitly and checked to exist before compiling.
7. **sccache does not work here**: CMake ignores the compiler launcher for
   MSVC. Removed.
8. **Save explicitly, not in post steps.** `actions/cache`'s post step was
   skipped when any step failed, which once discarded 80 minutes of
   dependency work; the build store's saves are ordinary steps, the
   libraries' right after they are built.
9. **`skip-release` hides two problems**: breakpad's `dump_syms` needs ATL
   headers the CI toolset lacks (deleted from `prepare.py`), and it doubles
   dependency disk use (hence the reclaim step).
10. **`ninja -k 0`** is set so one run reports every compile error rather than
    stopping at the first. The linker only runs once everything compiles, so
    expect link errors to surface one run later (`compile` mode links too).
11. **Tag the release at the start of the run.** 37158363951 built for four
    hours and then `gh release create` got HTTP 403 "Resource not accessible
    by integration" with a token that had `contents: write`: commits had been
    pushed to `patches` meanwhile, so the built commit was no longer the
    branch head (and it changed `win.yml`). Every release that published,
    on either client, was tagged while its commit was the head. "Tag the
    build." now creates `g<sha>` right after the configuration check and
    "Publish release." uses `--verify-tag` (`6120b243e6`); the build store's
    release is tagged at `dev`'s head.
12. **A pinned tool's folder can shadow the compiler.** "Pinned tools."
    first unpacked all of Strawberry's `c\bin\` for `ccache`, and GitHub
    puts `GITHUB_PATH` entries in front of what vcvars sets, so its `gcc.exe`
    (unpacked without `cc1`) stood before VS's `cl.exe`. CMake's compiler
    search walks PATH a directory at a time and takes `cc`/`gcc` before
    `cl` in each, so the app's configure picked that gcc and died
    ("cannot execute 'cc1'", run 37242382697). Validate never configures the
    app, so the validate run that approved the pins could not see it. Now
    only `ccache.exe` and the five DLLs it loads come out of `c\bin\` -
    the only `c\bin` tool 37158363951 used, from the image's Strawberry at
    the end of PATH.
13. **The link needs ~22.5 GB of memory on a 16 GB runner, so the page file
    decides it** (2026-10-15/16). Our own code carries embedded debug info
    (`/Z7`, "Telegram/CMakeLists.txt", for crash symbols), 17 GB of objects
    whose types `link.exe` merges into the 2.4 GB PDB. Measured by "Watch
    resources during the build." (`d06984dda6`), from scratch and from the
    cached tree alike: link.exe peaks at 22.5 GB and Windows grows the page
    file to 16-18 GB. **Which drive holds the page file is the runner's
    choice, not ours**: C:\pagefile.sys in 38808636826, D:\pagefile.sys in
    38869428265. With the tree also on C:, a C: page file ran the drive to
    zero and the PDB could not be written: LNK1140, or LNK1106 with exit
    code 1140 (38747334970, 38808636826), after a 59-64 minute link. It was
    never the cache - the restored libraries and tree were byte-identical
    to green builds'. The tree now lives on `D:\TBuild` (`f48e0c3ee7`;
    both aliases point there), leaving C: ~40 GB for a page file there.
    Two consequences: CMake records the tree's real path, so the out/
    salt went to 6; and **prepare.py keys every stage on the real paths of
    Libraries and ThirdParty**, so the move made every cached library
    "CHANGED" - 38869428265 rebuilt them all (2h05m) and, its restores
    being exact hits, saved none. The build store, which replaced the
    Actions caches the next day, holds them for D: since build #1.
14. **Read the linker's whole output, and its exit code.** CMake's
    `vs_link_exe` prints the linker's output only when the link fails, so a
    green log never shows it - not even "Creating library", which every
    link of this exe prints - and the 2,386 LNK4099 lines a failed link
    shows are not new: the libraries' PDBs are deleted by upstream's "Free
    up some disk space." in every build. "failed (exit code 1140)" is the
    fatal error's number (LNK1140) even when LNK1106 is the line printed.

### Debugging, and how not to waste builds

- **A failed `Expects`/`Assert` writes its message, file and line to `log.txt`
  before it dies**, via a deliberate null write — so it appears as an access
  violation `0xc0000005`. Don't read that as memory corruption.
- **`log.txt` is overwritten on every start.** Reproduce, then read it before
  relaunching.
- **The Windows Application event log** records both the crash time and the
  process start time.
- **Reading a dump.** Every `mode=build` run uploads a private artifact,
  `LoogriGram x64 Release symbols <tag>`, with the PDB for exactly that exe.
  Windows writes full dumps to `%LOCALAPPDATA%\CrashDumps`; open one with
  `cdb -z <dump> -y <dir>`, `!analyze -v`, `kb`. Builds up to `bd75c09660`
  have no PDB.
- **Don't dispatch a build to test what logging could settle.** Debug logs:
  launch with `-debug` (or type `debugmode` on the Settings page, outside the
  search box); they land in `app\DebugLogs\`.
- **Compare against upstream and the official client before theorising**,
  and against the full fork diff.
- **Check a port against upstream's own copy of the file before building.**
  A name the ported lines use can exist all over the tree and still be
  missing where it is used: part 4's port of `d17b03bdc2` read
  `state->lost`, a member upstream's local `State` had gained in another
  commit, and that cost full build 48427973535. For each ported commit,
  list the names its added lines use that upstream's version of the file
  (`<commit>^:<path>`) has and ours lacks outside those lines; each one is
  either from a header or a miss. `compile` mode catches these too (since
  2027-01-01), at the price of a run.
- **Collapsing `if (x) { return true; } ... return false;` into
  `return x;` needs `x` to convert to `bool` implicitly.** Upstream's types
  with an `explicit operator bool` (`Main::FreezeInfo` from
  `session().frozen()`) work in an `if` and fail in a `return`; content
  protection's removal did this three times and cost full build
  48873661132. Write `!!x` and check the type before reducing a condition.

---

## Traps in the tree

### Editing `lang.strings` alone changes nothing at runtime

`lang.strings` supplies only the compiled defaults. At startup the cached
cloud pack — about eleven thousand keys of Telegram's English — is replayed
over them and `Lang::Instance::applyValue` overwrites every value it carries.
So renaming the app in `lang.strings` alone did nothing; the tray still said
"Quit Telegram". `LoogriGram::Lang::KeepCompiledString` lists the keys whose
cloud value is ignored. **Only strings that name this program belong there**;
references to Telegram the service stay as they are.

### Never add or remove keys in `lang.strings`

It feeds a code generator whose key indices are **positional**, so inserting
one string renumbers every key after it. The incremental tree did not cope:
adding one key rebuilt five objects, not `lang_instance.cpp`, which sizes the
value array — and the binary asserted `"key < _values.size()"` on opening the
main menu. Changing a string's *text* is safe. Our own strings go in
`core/loogrigram_lang.cpp`. If a key must be added or removed — deleting a
feature removes its strings — **raise `OUT_CACHE_SALT` in the same commit**
(done for the five story keys, salt 5).

The wider hazard is unresolved: that build showed a generated-header change
not propagating to its dependents at all.

### Deleting a file: four lists, not one

Five builds in a row died before compiling a single object, each because
something still named a deleted file. Check all four:

| Where | How it names the file |
|---|---|
| `Telegram/CMakeLists.txt` | path relative to `SourceFiles` |
| `Telegram/cmake/*.cmake` | **a separate list** — `td_ui.cmake` holds the UI sources, and **resources too**: a `nice_target_sources(... ${res_loc} ...)` block, relative to `Resources` |
| `*.qrc` | path relative to the qrc |
| `*.style` | **bare icon name**, no extension, and **no platform guard** |

The style codegen parses every `.style` file on every platform, so deleting a
macOS-only icon breaks the *Windows* build; the fix is to delete the style
entry, not restore the asset. `generate_models.cmake` bakes every `*.obj`
under `Resources/art` into `.binobj`, so a `.obj` with no apparent reader is
a build input. `loogrigram-tools/check_lists.py` covers the first three and
the icon names, but not resource blocks: `680eee9198` deleted
`picker_html/picker.{css,js}` and left them in `td_ui.cmake`, which killed
build 37278372498 in configure. `check_deleted_refs.py <base>` searches the
whole tree for anything deleted since `<base>`; run it before a build.

### Scripted edits are the biggest source of self-inflicted damage

- **`sed '/marker/,+3d'` assumes it knows how long a block is.** One cut a
  composed icon in half; another took `setScreenIsLocked` with the function
  beside it; a third stranded `: nullptr)` in an initialiser list. Prefer
  exact-text edits.
- **Never cut a range between two markers without checking what is inside.**
  Slicing "to the next function" took nine unrelated methods once, because the
  function assumed to follow sat 370 lines further down. It compiled; only the
  linker caught it, after a 1h47m build. Anchor the end on the *next
  function's signature*, never on `}` or `};`, and include the leading tab
  when the anchor is indented, or the cut eats it.
- **Assert, don't just call, a guard.** A check whose result is ignored lets a
  range delete run anyway.
- **A script that edits several files should write them only at the end**, so
  a failed assertion leaves nothing half-applied.
- **Bash heredocs mangle backslashes.** Write Python edit scripts to a file
  and run that.
- **Read the seam back** — both sides of it, and ask what *else* went, not
  only whether the target is gone. `check_orphan_heads.py` diffs definition
  heads against a base commit; nothing catches it for `.style`, so
  brace-balance those by hand.
- **Transitive includes.** Deleting a header can drop an include another file
  got through it. After a deletion, check what the removed headers pulled in
  (`base/timer.h`, `base/weak_ptr.h` and similar).

### Other traps

- **Answer requests; don't drop them.** Both clients hand request tokens to
  native code before the send, so a silently dropped request strands its
  caller. Reply with a failure the caller already handles.
- **Preserve load-bearing side effects** — see `updateOnline` above.
- **Check what a dependency drags in before removing it.** Only kimageformats
  linked `libdav1d.a`, so disabling the Qt plugins produced 14 unresolved
  symbols.
- **Look for anything plugged with a forced failure that a caller still waits
  on.** That lens found `SponsoredMessages::request` dropping its callback,
  before ads were deleted outright.
- **"Every caller ignores this" is a claim to check, caller by caller.**
  Deleting `ReactionId::Paid` (`c25158eefc`) read an arriving paid reaction as
  an empty id on the strength of such a comment, and deleted the display filter
  that hid it, since that looked for the deleted id. `MessageReactions::change`
  ignored nothing: for seven weeks a post with stars showed a blank pill with a
  count, which crashed on `Expects(!id.empty())` when clicked. When a removal
  takes a filter with it, ask what the filter was keeping out.

---

## Tools

`loogrigram-tools/`, run from the repository root with Python 3:

| Script | Does |
|---|---|
| `check_lists.py` | every source in CMake lists and `.qrc` files exists; every icon a `.style` names resolves. Two lib_base false positives (`base_windows_safe_library.*`) are known. |
| `check_deleted_refs.py <base>` | every file deleted since `<base>` that anything still names: CMake source and resource lists, `.qrc`, `.style`, `#include`s |
| `check_orphan_heads.py <base>` | declaration heads left glued to the next definition by a removal, against a base commit |
| `check_styles.py` | what the style codegen would reject: undefined types, parents, fields and names |
| `unused_styles.py <file.style>` | style entries nothing reaches. Verify with grep; `colorIndex*` are upstream's deliberate `[[maybe_unused]]` |
| `prune_styles.py` | removes unreachable style entries repeatedly until none remain |
| `drop_styles.py <file.style> <names...>` | removes named definitions, brace-checked |
| `unused_icons.py` | icon files nothing names. `tray_monochrome.svg` and `poll/*.tgs` are known false positives |
| `removal_defs.py` | brace-aware helpers for scripted C++ removals |
| `sweep_desktop.py` | the leftover sweep's scanner: declarations nothing uses that the base used (see "Removed"); `sweep_query.py <names>` shows each one's occurrences and base users |

---

## Repo layout

- **`dev`** — the upstream baseline: tdesktop
  `80158983dba09d3bf5d96701f21473d6c34bf5f5`, imported as one commit (a
  shallow clone cannot be pushed to a fresh remote), plus the workflow and
  README. The default branch, so it is what the repo page shows.
- **`patches`** — all fork work. Build from it.
- Every deviation carries a `LoogriGram:` comment. `grep -rn "LoogriGram:"
  Telegram/SourceFiles` is the whole behavioural diff and the practical way to
  audit or rebase the fork. It is worth more than tidy code.
- Remotes: `upstream` is tdesktop; `origin` is
  `github.com/romanimpair-jpg/LoogriGram-Desktop` (public).
- Upstream's `AGENTS.md` forbids `Co-Authored-By:` trailers; this fork's
  commits carry them.

---

## Constraints and known limits

- **API ToS §3.3** requires third-party clients to show sponsored messages.
  Removing ads knowingly violates it. The exposure is the registered `api_id`,
  which Telegram can revoke; the mitigation is re-registration. Accepted, for
  personal use.
- §2.3/§2.4 bar "Telegram" in the app title and use of its logo; "LoogriGram"
  and our artwork comply.
- Sending a message is inherently visible; nothing here hides anything from
  Telegram's servers.
- Last-seen concealment is reciprocal: you see only a vague "recently" for
  others. Hiding the read date likewise costs seeing other people's.
- Per-account settings live in `Main::SessionSettings`, encrypted with the
  account key, and do not transfer between installs. App-level settings
  (`tdata/settingss`) do.

---

## Android

Built, signed with our own key and in use since 2026-09-10. It has its own
notes: **`loogrigram-android/LOOGRIGRAM.md`**. Several lessons are shared —
answering requests rather than dropping them, dependencies that drag others
out with them, reading scripted edits back — and the read-receipt finding
here is one the Android side depends on.
