# TS3 Voice Server

Minimalist voice server based on TeamSpeak SDK.

> **Platform:** Linux

## About

Lightweight voice communication server built for maximum efficiency:

- **Pure C** — minimal dependencies, maximum performance
- **TeamSpeak SDK** — professional audio quality with low latency
- **Simple setup** — clone, compile, run

### Specs

| Parameter | Value |
|-----------|-------|
| RAM | ~10 MB |
| Disk | ~11 MB |
| Dependencies | TeamSpeak Server SDK only |
| Audio quality | OPUS codec, highest quality |

Runs on any Linux device, including low-end VPS and single-board computers (Raspberry Pi, etc.).

## Quick Start

### 1. Compile
```
gcc server.c -I./teamspeak_sdk/include -L./teamspeak_sdk/bin -lts3server -Wl,-rpath,'$ORIGIN/teamspeak_sdk/bin' -o server
```

### 2. Run

```bash
./server
```

You will be prompted to enter:
- **Port** (default: 9987)
- **Password** (default: secret)

```
TeamSpeak 3 Server Starting...

Enter port (default 9987): 9987
Enter password (default 'secret'): mypassword

Starting server on port 9987 with password 'mypassword'

--- Server running. Press 'q' to shutdown ---
```

### 3. Client Configuration

Clients need to create `.env` file in their project root:

```env
IP=YOUR_SERVER_IP
PORT=9987
PASSWORD=mypassword
```

## Usage

- Server starts and waits for client connections
- Press **q** to gracefully shutdown the server
- Keypair is automatically saved to `keypair_PORT.txt` for persistence

## Requirements

- Linux (x64)
- GCC
- TeamSpeak Server SDK
