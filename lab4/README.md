# Lab4 TCP System Metrics Suite

## Projects

- `Server/Server.vcxproj` - WinAPI TCP server.
- `Client1/Client1.vcxproj` - sends the first metric set.
- `Client2/Client2.vcxproj` - sends the second metric set.
- `Lab4.sln` - solution containing all three projects.

These are new independent C++ WinAPI projects. They do not depend on the lab1–3 project files.

## Run order

1. Build `Lab4.sln` using `Debug|x64` or another matching configuration.
2. Start `Server.exe` first.
3. Start `Client1.exe` and `Client2.exe` from the same computer.
4. The server listens on TCP port `27015` and accepts two reports from `127.0.0.1`.

The clients are configured for localhost. To use another host, change the address passed to `Lab4::ConnectToServer` in the client source files.

## Metrics

Client 1 sends:

- `SM_SERVERR2` - operating-system version metric.
- `SM_CMONITORS` - number of monitors.
- `BITSPIXEL` - color depth from `GetDeviceCaps`.

Client 2 sends:

- `SM_CXSCREEN` - desktop screen width. The assignment describes this as background color, but this Windows constant returns width.
- `SM_CXICON` - default desktop icon width.
- `LOGPIXELSX` - horizontal DPI from `GetDeviceCaps`.

Reports are newline-delimited and contain a `CLIENT` header followed by labeled values and an `END` marker. The server displays the received labels and values in its WinAPI window.
