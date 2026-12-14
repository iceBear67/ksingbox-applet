# Ksingbox

A KDE Plasma 6 panel widget for mihomo and other Clash-compatible cores. It shows live upload and download speed, a rolling traffic chart, today and session usage, active connections, and the proxy groups reported by the Clash API. You can test proxy latency, select nodes, and inspect or close connections from the popup.

Developed against Plasma 6.8.4 and mihomo v1.19.34. The API client and QML components were verified separately; the manual test checklist below covers the full widget inside a live Plasma session.

## Features

- Panel view with a live sparkline and up/down speed, plus a tooltip with current values.
- Popup with a rolling area chart, download/upload speeds, today and session totals, active connection count, core version, proxy groups with on-demand latency testing and node selection, and an active connections list with filtering, sorting, and closing actions.
- Node selection through `PUT /proxies/<group>` for Selector groups. URLTest, Fallback, LoadBalance, and Relay groups show their current selection and latency but are marked as automatic and cannot be selected manually.
- Daily usage counters persisted in `~/.config/ksingbox/usage.ini`, keyed per widget instance. Session totals start when the widget starts.
- Reconnect when the core restarts, with exponential backoff capped at 30 seconds.
- Configurable API address, secret, chart window, and whether the panel shows the sparkline.
- Context menu actions for refreshing data and resetting the traffic counters.

## Requirements

- KDE Plasma 6.0 or newer.
- Qt 6.6 or newer with Core, Network, WebSockets, and Qml.
- Extra CMake Modules (ECM), a C++17 compiler, and CMake 3.21 or newer.
- A Clash-compatible core with the external controller enabled, such as mihomo.

On Arch Linux:

```bash
sudo pacman -S --needed base-devel cmake extra-cmake-modules qt6-base qt6-declarative qt6-websockets
```

`plasma-desktop` is already installed on a Plasma desktop. `plasma-sdk` provides `plasmoidviewer` if you want to test the widget outside a panel.

## Build and install

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$HOME/.local"
cmake --build build
cmake --install build
```

The install step places the package in `~/.local/share/plasma/plasmoids/com.icybear.ksingbox/`. The C++ QML plugin is built into `contents/code/` inside that package, so no separate system-wide QML module is required.

Check the installation:

```bash
kpackagetool6 --type Plasma/Applet --show com.icybear.ksingbox
```

Make Plasma reload the list of applets:

```bash
systemctl --user restart plasma-plasmashell.service
```

Replace `$HOME/.local` with another prefix if you prefer. The default CMake prefix is `/usr/local` and usually needs root.

## Configure the core

The widget expects an HTTP address that serves the Clash API. For mihomo, add this to the configuration:

```yaml
external-controller: 127.0.0.1:9090
secret: ""
```

If `secret` is set, enter the same value in the widget configuration. The widget sends it as `Authorization: Bearer <secret>`. For a reverse proxy, the API address may include a path prefix, for example `https://example.com/clash`.

The widget reads `/version`, `/proxies`, `/group/<group>/delay`, `/connections`, and the `/traffic` WebSocket. It writes through `PUT /proxies/<group>`, `DELETE /connections/<id>`, and `DELETE /connections`. It does not start, stop, or restart the core.

Add the widget: right-click the panel, choose **Add Widgets**, and search for **Ksingbox**. Then open the widget settings and set the API address and secret.

Settings:

| Setting | Default | Description |
| --- | --- | --- |
| API address | `http://127.0.0.1:9090` | External controller address, with optional path prefix; `http://` may be omitted |
| API secret | empty | Bearer token used by the API |
| Chart window | 60 seconds | Chart range: 30 s, 60 s, 2 min, or 5 min |
| Show live chart | on | Draw the sparkline in the panel view |

## Usage notes

- Click the panel widget to open the popup. The compact view shows the icon, a 30-second sparkline, and upload/download speed. In a vertical panel the icon and speeds stack and the sparkline is hidden.
- The popup header shows the core name and version and the connection count. When the API cannot be reached, the status dot turns red and the reason replaces the version line.
- Switch between **Proxies** and **Connections** below the traffic card.
- Group pills select which proxy group to display. The active group's nodes appear below with their latest latency. A node marked with a highlighted row is the current selection.
- Automatic groups are labeled `automatic`. Their node rows are read-only.
- The refresh button in the header reloads connections, groups, and version, and triggers a latency test for the active group. The refresh button beside the **Proxies** / **Connections** tabs triggers a latency test for the active group (`GET /group/<group>/delay`) and reloads the updated node latencies. The group list also reloads when the popup opens and after a successful node selection.
- The **Connections** view lists active connections with target host and port, protocol and inbound type, proxy chain, matched rule, process name, cumulative traffic, and live speed. You can filter connections, sort by newest, download, upload, or speed, close individual connections, or close all connections from the header action.
- Failed actions appear below the traffic card with the HTTP error.
- Right-click the widget for **Refresh** and **Reset traffic counters**.

Today's usage counts traffic observed while the widget is running. It is saved every 30 seconds and when the widget is destroyed. It resets after midnight. If the core is not running while the widget starts, the counters begin from the traffic observed after the first successful connection. The usage file is separate from the Plasma applet configuration and can be deleted to clear all saved counters:

```bash
rm ~/.config/ksingbox/usage.ini
```

## Manual test checklist

Use this list on a desktop with a running mihomo instance and the widget installed.

1. **Install and add the widget**: restart `plasma-plasmashell.service`, add **Ksingbox** to a horizontal panel. The panel shows the VPN icon, upload and download speeds, and a small sparkline.
2. **Open the popup**: click the widget. The popup shows the core version (mihomo vX.Y.Z), today and session totals, and the active connection count.
3. **Live traffic**: download a large file through the core's proxy port. Speeds, the chart, today totals, session totals, and the connection count update every second. Compare the speeds with the core's dashboard or `curl` against `/connections`.
4. **Chart window**: set the chart window to 2 minutes and 5 minutes in the settings; the chart range expands and the time label changes.
5. **Panel sparkline**: turn off **Show live chart**; the panel keeps the icon and speeds and hides the sparkline. Turn it back on.
6. **Node selection**: in a Selector group, click a node. The row becomes selected and the API reports the new `now` value:

   ```bash
   curl -s -H 'Authorization: Bearer <secret>' http://127.0.0.1:9090/proxies
   ```

   Repeat for another group. The selected group is remembered after closing and reopening the popup.
7. **Automatic groups**: open a URLTest group. The header shows `automatic`, and node rows do not respond to clicks. Latency chips show the latest delay or a dash.
8. **Group latency test**: click the refresh button beside the tabs (or in the header); a busy indicator appears while `/group/<group>/delay` runs and node latency chips update with the new delays.
9. **Connections view**: switch to the **Connections** tab; active connections appear with host, protocol, proxy chain, rule, and traffic. Filter by host or rule, change the sort mode, close one connection, and close all connections.
10. **Core restart**: stop the core. Within about 15 seconds the popup header shows **Not connected** with the transport error, active connections drop to zero, and speeds return to zero. Start the core again; the widget reconnects on its own (the first retry is about 3 seconds, later retries back off up to 30 seconds) and the version and groups return.
11. **Wrong secret**: set a wrong secret in the settings and apply. The header shows **Authentication failed**. Restore the correct secret; data returns without restarting Plasma.
12. **Unreachable address**: set the API address to a closed port. The header shows **Connection refused**. Restore the address and use **Refresh** from the context menu if you do not want to wait for the retry.
13. **Usage persistence**: generate traffic, restart `plasma-plasmashell.service`, and reopen the popup. Today's totals remain. Session totals start again from zero. Use **Reset traffic counters** and confirm that today's values become zero; check `~/.config/ksingbox/usage.ini` afterwards.
14. **Action errors**: stop the core and click a node within the 15-second connection freshness window, before the widget marks itself disconnected. The request fails, the optimistic selection is rolled back, and an error line appears below the traffic card.
15. **Theme and layout**: test with a dark and a light Plasma theme, and with a vertical panel. Labels should remain readable, the chart should keep its contrast, and the popup should fit without a vertical scrollbar.

## Troubleshooting

**The widget shows Not connected with Connection refused.** The core is not running or `external-controller` is not enabled, or the address and port do not match. Test the API directly:

```bash
curl -s -H 'Authorization: Bearer <secret>' http://127.0.0.1:9090/version
```

**Authentication failed.** The secret in the widget differs from the core's `secret`. Clear both to test without authentication.

**The widget does not appear after installation.** Confirm the package path with `kpackagetool6 --type Plasma/Applet --show com.icybear.ksingbox`, then restart `plasma-plasmashell.service` or log out and back in.

**HTTPS with a self-signed certificate fails.** Qt rejects certificates it cannot verify. Use HTTP on the loopback interface or install a trusted certificate for the API.

**Latency values stay unchanged.** Proxy groups are fetched when the popup opens and after a node selection; press either refresh button to run a live latency test for the active group. They are not polled in the background to avoid resetting the node list while you browse it.

**Usage seems lower than the core's totals.** Today and session counters add up the changes in `/connections` totals while the widget is running. Traffic while Plasma or the widget was stopped is not included, and the first sample after startup only establishes a baseline.

## Uninstall

```bash
kpackagetool6 --type Plasma/Applet --remove com.icybear.ksingbox
rm -f ~/.config/ksingbox/usage.ini
systemctl --user restart plasma-plasmashell.service
```

The Plasma applet configuration is stored in Plasma's own applet configuration file and is removed with the applet.

## Source layout

```
CMakeLists.txt                  build, package staging, install
src/clashclient.{h,cpp}         HTTP and WebSocket client, usage accounting
src/connectionmodel.{h,cpp}     active connections list model with filtering and sorting
src/ksingboxplugin.{h,cpp}      QML type registration
package/metadata.json           applet metadata
package/contents/config/        KConfigXT entries and ConfigModel
package/contents/ui/config/     settings page
package/contents/ui/            panel and popup QML, chart, formatting
package/contents/code/qmldir    points QML at the built plugin
```

The QML plugin is a local module inside the applet package. The applet imports it with `import "../code"`, which keeps the installation to a single package and avoids a system-wide QML module.

## License

MIT. See `LICENSE`.
