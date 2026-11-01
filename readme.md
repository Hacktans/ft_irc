*This project has been created as part of the 42 curriculum by hadalici, mdonmeze.*

# ft_irc — Internet Relay Chat Server

## Description

**ft_irc** is a custom Internet Relay Chat (IRC) server written in **C++98** according to the [RFC 1459](https://datatracker.ietf.org/doc/html/rfc1459) and [RFC 2812](https://datatracker.ietf.org/doc/html/rfc2812) specifications. The goal of the project is to build a non-blocking TCP/IP server capable of multiplexing multiple concurrent IRC clients through a single `poll()` event loop without forking.

### Key Features and Architecture

* **Single `poll()` I/O Multiplexing (`Server`):** Handles incoming client connections, non-blocking socket reads (`POLLIN`), buffered socket writes (`POLLOUT`), and disconnections (`POLLHUP`, `POLLERR`, `POLLNVAL`) within a single event loop.
* **Packet Aggregation (`Client`):** Maintains per-client input and output buffers so fragmented TCP packets (such as partial commands sent via `nc` with `Ctrl+D`) are reassembled up to `\n` / `\r\n` boundaries before execution.
* **Channel & Privilege Management (`Channel`):** Supports multi-user channels, regular members, and channel operators (`@`) with real-time message broadcasting and automatic cleanup of empty channels.
* **Port & Argument Validation (`Parse`):** Validates the command-line listening port (`1024–65535`) and server connection password prior to socket initialization.

### Supported Commands and Channel Modes

| Category | Command / Mode | Description |
| :--- | :--- | :--- |
| **Registration & Session** | `PASS <password>` | Authenticates the client against the server password prior to registration. |
| **Registration & Session** | `NICK <nickname>` | Sets or updates the client's unique nickname on the server. |
| **Registration & Session** | `USER <user> <mode> <unused> :<realname>` | Registers the client's username and real name to complete the connection handshake. |
| **Registration & Session** | `QUIT [:reason]` | Disconnects the client cleanly and notifies shared channels. |
| **Channel Operations** | `JOIN <#channel>[,#ch2] [key[,key2]]` | Creates or joins one or more channels, enforcing `+i`, `+k`, and `+l` restrictions. |
| **Channel Operations** | `PART <#channel>[,#ch2] [:reason]` | Leaves one or more active channels with an optional parting message. |
| **Messaging** | `PRIVMSG <target> :<message>` | Sends private messages to an individual nickname or broadcasts to a `#channel`. |
| **Messaging** | `NOTICE <target> :<message>` | Sends notices to a user or `#channel` without triggering automatic error replies. |
| **Operator Commands** | `KICK <#channel> <nick> [:reason]` | Ejects a target client from the specified channel (channel operators only). |
| **Operator Commands** | `INVITE <nick> <#channel>` | Invites a target user to join a channel and grants access through `+i` restrictions. |
| **Operator Commands** | `TOPIC <#channel> [:<topic>]` | Views or updates the channel topic (restricted to operators when `+t` is active). |
| **Channel Mode (`MODE`)** | `±i` (Invite-Only) | Enables or disables invite-only access for a channel. |
| **Channel Mode (`MODE`)** | `±t` (Topic Lock) | Restricts `TOPIC` modifications exclusively to channel operators. |
| **Channel Mode (`MODE`)** | `±k <key>` (Channel Key) | Sets or removes the password required to join the channel. |
| **Channel Mode (`MODE`)** | `±o <nick>` (Operator Privilege) | Grants or revokes channel operator (`@`) privileges for a member. |
| **Channel Mode (`MODE`)** | `±l <limit>` (User Limit) | Sets or removes the maximum number of concurrent members allowed in the channel. |

## Instructions

### Compilation

The project compiles with `c++` using strict C++98 flags (`-Wall -Wextra -Werror -std=c++98`). Run the following `Makefile` rules from the root of the repository:

```bash
# Compile the ircserv executable
make

# Remove object files
make clean

# Remove object files and the ircserv binary
make fclean

# Rebuild the entire project from scratch
make re
```

### Execution

Start the server by passing a listening port (`1024–65535`) and a connection password:

```bash
./ircserv 6667 mysecretpassword
```

### Connecting and Testing with Netcat (`nc`)

Connect to the server using `nc -C` (which sends `\r\n` line endings):

```bash
nc -C 127.0.0.1 6667
PASS mysecretpassword
NICK tester
USER tester 0 * :Test User
```

Once registered, test channel creation, messaging, and operator commands directly over Netcat:

```text
JOIN #42istanbul
TOPIC #42istanbul :Welcome to our ft_irc channel!
MODE #42istanbul +itk secretkey
MODE #42istanbul +l 10
INVITE friend_nick #42istanbul
MODE #42istanbul +o friend_nick
PRIVMSG #42istanbul :Hello channel!
KICK #42istanbul friend_nick :Testing kick command
PART #42istanbul :Leaving channel
QUIT
```

### Testing Partial Packets with Netcat (`nc`)

To verify that the server buffers and reconstructs partial packets properly, send a single command across multiple TCP packets by pressing `Ctrl+D` between fragments (`JOIN`, then ` #test`, then `Enter`).

## Resources

### Protocol Specifications & Technical Documentation

* [RFC 1459 — Internet Relay Chat Protocol](https://datatracker.ietf.org/doc/html/rfc1459): Original IRC specification covering message framing, prefixes, commands, and numeric replies.
* [RFC 2812 — Internet Relay Chat: Client Protocol](https://datatracker.ietf.org/doc/html/rfc2812): Updated client protocol specification for registration, channel modes, and error codes.
* [Beej's Guide to Network Programming](https://beej.us/guide/bgnet/): Comprehensive guide to POSIX sockets, `setsockopt()`, `fcntl()`, non-blocking I/O, and `poll()` multiplexing.
* [Linux Man Pages — `poll(2)`](https://man7.org/linux/man-pages/man2/poll.2.html) and [`recv(2)` / `send(2)`](https://man7.org/linux/man-pages/man2/recv.2.html): System call specifications for event-driven descriptor monitoring.

### Use of AI

In accordance with the 42 curriculum guidelines, AI tools were used as a learning and review assistant for the following tasks and project components:

* **Specification & Compliance Review (`Server/Server.cpp`, `Channel/Channel.cpp`):** Auditing the `poll()` event loop, non-blocking `POLLIN` / `POLLOUT` socket buffer architecture, and `recv()` / `send()` error handling against the `ft_irc` subject rules.
* **RFC Numeric Reply Verification (`Server/NumericReply.hpp`, `Commands/`):** Cross-checking standard IRC numeric reply formats (`001`, `324`, `331`, `332`, `341`, `353`, `366`, and `4xx` error replies).
* **Edge-Case Analysis & Testing (`Commands/`):** Identifying edge cases in `MODE` flag parsing (`±i`, `±t`, `±k`, `±o`, `±l`), abrupt client disconnections (`POLLHUP`), and fragmented packet reconstruction.
* **Documentation (`readme.md`):** Structuring and proofreading the project documentation in English to satisfy Chapter V of the subject.
