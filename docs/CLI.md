# Standalone `sms` command line

```sh
sms --help
sms '/games/Super Mario Sunshine (USA).iso' --window --fullscreen=off \
  --window_size=1280x800 --audio_out=null --bindings='/home/me/quiet controls.txt'
sms GMSE01.iso --mario_shirt=on --mario_sunglasses=on --coop_split=stacked
sms GMSE01.iso --multiplayer=join --multiplayer_address=friend.example:24002 --multiplayer_name='Player One'
```

Use `--name=value`, with underscores as shown. Quote a value that contains spaces or shell punctuation. Keep the disc as a positional argument; it works before or after the flags. The existing settings-table options and the bare switches in `--help` are unchanged. Their values and platform limits are described in [Options](../README.md#options), [`settings.txt`](../settings.txt) and the linked subsystem docs.

An explicit value wins over the same environment variable and `settings.txt` for this process. If you omit the flag, the engine reads the same environment and preferences as before. A later repeat of a value flag wins. Flags select starting values; an explicit in-game edit can still change a setting and save that edit normally. Launch overrides themselves do not write preferences. Normal play can still save progress. This is the native executable's interface, not the Korri wrapper.

## Additional standalone controls

For `on|off`, `1|0`, `true|false` and `yes|no` also work. Unrecognized fixed choices and malformed numeric arguments exit with status 2. Asset and bindings paths are handled by the existing consumers and are relative to the working directory unless absolute.

| Option | Values and effect | Existing consumer |
|---|---|---|
| `--window_size=WIDTHxHEIGHT` | Initial window client size, width 320–16384, height 240–16384. Overrides `window_scale` for windowed startup; fullscreen, compositor rules and live resize can change the size after creation. | `SMS_WINDOW_SIZE`, `platform/gx/src/gx_platform.cpp` |
| `--audio_out=sdl\|null` | SDL device or no device. `null` keeps audio mixing and DMA timing running; it is neither `audio=off` nor a mono mode. `sdl` still needs `audio` enabled and a working device. | `SMS_AUDIO_OUT`, `platform/audio/ai.cpp` |
| `--audio_swap=on\|off` | Swap AI DMA channel pairs (stock behavior), or leave them in DMA order. | `SMS_AUDIO_SWAP`, `platform/audio/ai.cpp` |
| `--bindings=FILE` | Read this keyboard/controller bindings file instead of searching for `bindings.txt`. Built-in bindings are still the base. | `SMS_BINDINGS`, `platform/pad/pad.cpp` |
| `--close_camera_cstick=on\|off` | Let the C-stick turn the close-up camera and aim FLUDD in place. | `SMS_CLOSE_CAMERA_CSTICK`, `platform/pad/pad.cpp` |
| `--gc_adapter=VID:PID` | Add a compatible USB adapter ID, four hex digits in each half. | `SMS_GC_ADAPTER`, `platform/pad/gc_adapter.cpp` |
| `--no_gc_adapter=on\|off` | `on` leaves the GameCube adapter to SDL; `off` allows the native reader. The legacy environment variable still disables the reader by its presence, even if its value is `0`. | `SMS_NO_GC_ADAPTER`, `platform/pad/gc_adapter.cpp` |
| `--mario_look=DIR\|off` | Use a prepared Mario texture pack ahead of other texture packs, or don't use one. | `SMS_MARIO_LOOK`, `platform/gx/src/gx_hires.cpp`, `ext/look` |
| `--mario_shirt=on\|off`, `--mario_sunglasses=on\|off` | Force each piece of Mario's outfit independently. `off` does not stop the original game's sunglasses stand from working. | `SMS_MARIO_SHIRT`, `SMS_MARIO_SUNGLASSES`, `ext/outfit` |
| `--coop=on\|off` | Allow or disallow local player 2. It does not join player 2. Online multiplayer still disables local co-op. | `SMS_COOP`, `ext/coop`, `platform/pad/pad.cpp` |
| `--coop_split=side-by-side\|stacked` | Split left/right or top/bottom, with player 1 first. | `SMS_COOP_SPLIT`, `ext/coop` |
| `--coop_character=ID` | Player 2's character (`mario` or installed character ID). Without a selection player 2 uses the port's normal co-op look. | `SMS_COOP_CHARACTER`, `ext/coop/game/coop_character.cpp` |
| `--coop_look=COLORS\|off`, `--multiplayer_look=COLORS\|off` | Player 2's Mario colors, or the colors sent to online peers. Quote a list like `'hat=2fa846;shirt=2fa846'`. `off` clears the override. | `SMS_COOP_LOOK`, `SMS_MULTIPLAYER_LOOK`, `ext/coop`, `ext/multiplayer` |
| `--mario_paint=DIR\|off` | Prepared paint assets for drawing those colors; this is a data folder, not a module. | `SMS_MARIO_PAINT`, `ext/multiplayer/sync/mp_look.cpp` |
| `--multiplayer=host\|join\|off` | Host from your own save, join a host, or play offline. Hosting opens the game's UDP port. A join requires an address from a flag or the environment. | `SMS_MULTIPLAYER`, `ext/multiplayer/net/mp_net.cpp` |
| `--multiplayer_address=HOST[:PORT]`, `--multiplayer_port=1..65535` | Address for joining (also `[ipv6]:port`); separate port for hosting or when the join address omits it. Default 24002. | `SMS_MULTIPLAYER_ADDRESS`, `SMS_MULTIPLAYER_PORT`, `ext/multiplayer/net/mp_net.cpp` |
| `--multiplayer_name=NAME`, `--multiplayer_max_players=2..8`, `--multiplayer_timeout=SECONDS` | Display name (first 23 bytes), host capacity including host, and silence timeout (>1 and ≤3600 seconds). | `SMS_MULTIPLAYER_NAME`, `SMS_MULTIPLAYER_MAX_PLAYERS`, `SMS_MULTIPLAYER_TIMEOUT`, `ext/multiplayer/net/mp_net.cpp` |
| `--multiplayer_names=on\|off`, `--multiplayer_status=on\|off`, `--multiplayer_collision=on\|off` | Overhead names, corner list, and the host's initial player collision setting. | `SMS_MULTIPLAYER_NAMES`, `SMS_MULTIPLAYER_STATUS`, `SMS_MULTIPLAYER_COLLISION`, `ext/multiplayer` |
| `--hud_hide_coins`, `--hud_hide_shines`, `--hud_hide_blue_coins`, `--hud_hide_health`, `--hud_hide_water`, `--hud_hide_lives`, `--hud_hide_red_coins` (each `=on\|off`) | Parts suppressed **when HUD Mode is Hidden**. `off` keeps a part visible. The saved part choices remain separate; editing another HUD row does not write the overridden value. | Existing HUD rows and saved `hud.txt`, `platform/misc/port_hud_settings.cpp` |

## Coverage and exclusions

32 added value flags: 1 window, 2 audio, 4 input, 3 player-one outfit, 4 co-op, 1 shared paint asset, 10 online play and 7 saved HUD-part choices. The 25 added aliases cover existing environment consumers; the seven HUD part flags cover saved menu controls. Existing launcher metadata is unchanged.

This inventory follows the options and controls in the [README](../README.md), [development environment reference](DEVELOPMENT.md#environment-variables), per-subsystem docs in [`platform`](../platform) and extension guides in [`ext`](../ext), checked against each actual consumer. It does not turn every environment variable into a switch:

- Disc root is already a positional input; build/runtime paths, preference and cache plumbing, rich-presence and achievement handoffs are not new launch options.
- Audio bypass/timing (`SMS_NO_AUDIO`, timeouts, DSP filters/FX/threads, WAV and ARAM dumps), GPU loader/device tuning, texture cache/synchronous debug policy, renderer internals and similar backend controls remain environment-only.
- Native module loading, code mods, module hot reload, injected Vulkan libraries and the generic `SMS_*` namespace are not newly exposed. Existing flags such as `native_mods` retain their old behavior.
- Warp, cheats, demos, replay, scripted input, screenshots/dumps, determinism and test/trace hooks are not new public CLI controls. Neither are dedicated server policy, room-service handoff or network simulation/debug controls. Local co-op and regular online play use their existing features, not these hooks.
- Composite menu presets are not launch flags: set their actual component controls. This change does not add new game rules or new saved defaults.
