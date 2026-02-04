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

### 1. Server Setup

#### 1.1 Create `.env` file

Before running the server, create a `.env` file in the **server project root**:

```env
PORT=9987
PASSWORD=your_secret_password
```

| Parameter | Description |
|-----------|-------------|
| `PORT` | Port for client connections (default: 9987) |
| `PASSWORD` | Password for authentication |

#### 1.2 Compile

```bash
gcc server.c -I./teamspeak_sdk/include -L./teamspeak_sdk/bin -lts3server -Wl,-rpath,'$ORIGIN/teamspeak_sdk/bin' -o server
```

#### 1.3 Run

```bash
./server
```

```
TeamSpeak 3 Server Starting...
Starting server on port 9987 with password 'your_secret_password'

--- Server running. Press 'q' to shutdown ---
```

### 2. Client Setup

#### 2.1 Create `.env` file

Create a `.env` file in the **client project root** with the same `PORT` and `PASSWORD` as the server:

```env
IP=YOUR_SERVER_IP
PORT=9987
PASSWORD=your_secret_password
```

| Parameter | Description |
|-----------|-------------|
| `IP` | Server IP address |
| `PORT` | Must match server `PORT` |
| `PASSWORD` | Must match server `PASSWORD` |

#### 2.2 Connect

After the server is running, launch the client. If `PORT` and `PASSWORD` match the server configuration, the connection will be established successfully.

## Configuration Summary

```
+------------------+                    +------------------+
|     SERVER       |                    |     CLIENT       |
+------------------+                    +------------------+
| .env             |                    | .env             |
| ├─ PORT=9987     | ◄── must match ──► | ├─ PORT=9987     |
| └─ PASSWORD=xxx  | ◄── must match ──► | ├─ PASSWORD=xxx  |
+------------------+                    | └─ IP=server_ip  |
                                        +------------------+
```

## Usage

- Server starts and waits for client connections
- Press **q** to gracefully shutdown the server
- Keypair is automatically saved to `keypair_PORT.txt` for persistence

## Requirements

- Linux (x64)
- GCC
- TeamSpeak Server SDK
