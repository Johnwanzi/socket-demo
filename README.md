# Socket Communication Program

A simple socket client-server communication program implemented in C language with bidirectional messaging capabilities.

## Features

- TCP socket communication support
- Command-line parameter selection for server or client startup
- **True bidirectional communication**: Both server and client can actively send messages
- **Multithreaded architecture**: Uses pthread for concurrent message sending and receiving
- Automatic client connection to server
- Interactive message sending support
- CMake build management
- Automatic compilation (via startup scripts)
- Process and port cleanup utilities

## Build Instructions

### Using CMake

1. Create build directory:
```bash
mkdir build
cd build
```

2. Generate Makefile:
```bash
cmake ..
```

3. Compile the program:
```bash
make
```

After compilation, the executable will be located at `build/bin/socket_comm`

## Usage Methods

### Method 1: Using Convenience Scripts (Recommended)

#### Start Server
```bash
./start_server.sh
```

#### Start Client
```bash
./start_client.sh
```

#### Cleanup Processes and Ports
```bash
./cleanup.sh
```

### Method 2: Direct Program Execution

#### Start Server
```bash
./build/bin/socket_comm server
```

#### Start Client
```bash
./build/bin/socket_comm client
```

## Usage Steps

### Using Convenience Scripts (Recommended)

1. **First, start the server**:
   ```bash
   # In terminal 1
   ./start_server.sh
   ```
   The script will automatically check if the program is compiled, display colored prompt information, and start the server.

2. **Then start the client**:
   ```bash
   # In terminal 2
   ./start_client.sh
   ```
   The script will automatically detect if the server is running and start the client connection.

3. **Perform bidirectional communication**:
   - **Both server and client can actively send messages**
   - Type messages at either end and press Enter to send to the other party
   - The other party will receive and display messages in real-time
   - Type `quit` to disconnect the current connection (server continues waiting for new connections)
   - Client can reconnect to the same server multiple times

4. **Clean up when needed**:
   ```bash
   ./cleanup.sh
   ```
   Use this script to clean up any remaining processes or port occupations.

### Script Features

- **Automatic compilation**: Automatically performs complete compilation if program is not compiled
- **Intelligent detection**: Automatically checks if program is compiled and various dependencies
- **Port detection**: Detects if server is already running
- **Colored output**: Friendly user interface prompts
- **Error handling**: Provides detailed error information and solution suggestions
- **Usage guidance**: Built-in usage instructions and tips
- **Process cleanup**: Comprehensive cleanup of processes and port usage

## Project Architecture

### Core Program Files
- `main.c` - Main program entry point, handles command-line arguments
- `server.c` - Server implementation
- `client.c` - Client implementation
- `CMakeLists.txt` - CMake build configuration

### Convenience Scripts
- `start_server.sh` - Server startup script (supports automatic compilation)
- `start_client.sh` - Client startup script (supports automatic compilation)
- `cleanup.sh` - Process and port cleanup script

## Technical Details

- Uses TCP protocol for communication
- Default port: 8080
- Buffer size: 1024 bytes
- **Multithreaded architecture**: Uses pthread library for concurrency
- **Bidirectional communication**: Each end has independent sending and receiving threads
- Supports address reuse options
- Includes error handling and connection management
- Thread-safe message processing

## System Requirements

- Linux operating system
- GCC compiler with C99 support
- CMake (version 3.10 or higher)
- pthread library
- Standard build tools (make)

## Troubleshooting

### Common Issues

1. **Port already in use**:
   ```bash
   ./cleanup.sh  # Clean up port usage
   ```

2. **Compilation errors**:
   - Ensure CMake and GCC are installed
   - Check if pthread library is available
   - Verify source code syntax

3. **Connection failed**:
   - Ensure server is started first
   - Check if port 8080 is available
   - Verify firewall settings

### Cleanup Operations

The `cleanup.sh` script provides comprehensive cleanup functionality:
- Terminates all socket_comm related processes
- Releases port 8080 occupation
- Provides detailed status information
- Suggests next steps after cleanup

## Notes

- Ensure port 8080 is not occupied by other programs
- Start the server before starting the client
- Program developed and tested in Linux environment
- Use the cleanup script if you encounter process or port issues
