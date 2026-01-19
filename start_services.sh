#!/bin/bash

# Check if running in bash
if [ -z "$BASH_VERSION" ]; then
    echo "Please run this script with bash, not sh."
    echo "Usage: ./start_services.sh"
    exit 1
fi

# --- Pre-flight Check: Kill processes on required ports ---
echo "--- Checking for running services on ports 5000, 54321, 12345 & 12346 ---"
for port in 5000 54321 12345 12346; do
    # Find the PID using the port
    pid=$(lsof -t -i:$port)
    if [ -n "$pid" ]; then
        echo "Process with PID $pid found on port $port. Terminating it."
        kill -9 $pid
        # Wait a moment for the port to be released
        sleep 1
    else
        echo "Port $port is free."
    fi
done
echo

# Function to clean up background processes on exit
cleanup() {
    echo "Shutting down services..."
    # Kill the Python backend process
    if [ ! -z "$python_pid" ]; then
        # Use kill on the process group to ensure all children are terminated
        kill -- -$python_pid 2>/dev/null
        echo "Python backend (PID: $python_pid) and its children stopped."
    fi
    # The Qt application is in the foreground, so it will be terminated by Ctrl+C
    exit 0
}

# Trap Ctrl+C (SIGINT) and call the cleanup function
trap cleanup SIGINT

# --- Step 1: Build the Qt Application ---
echo "--- Building Qt Application ---"
(
    cd qt_core || exit
    # Run qmake only if Makefile is older than project file
    if [ ! -f "Makefile" ] || [ "qt_core.pro" -nt "Makefile" ]; then
        qmake qt_core.pro
    fi
    make
)

# Check if the build was successful
if [ ! -f "qt_core/qt_core" ]; then
    echo "Qt build failed. Aborting."
    exit 1
fi
echo "Qt build successful."
echo

# --- Step 2: Build Electron UI (TypeScript) ---
echo "--- Building Electron UI (TypeScript) ---"
(
    cd electron_ai_ui || exit
    echo "Ensuring Electron UI dependencies are installed..."
    # Explicitly delete node_modules/electron to force a clean re-installation
    if [ -d "node_modules/electron" ]; then
        echo "Deleting existing node_modules/electron to force a clean install..."
        rm -rf node_modules/electron
    fi
    cnpm install # Ensure dependencies are installed, including electron
    npx tsc # Compile TypeScript
)
if [ ! -f "electron_ai_ui/dist/renderer.js" ]; then
    echo "Electron UI TypeScript compilation failed. Aborting."
    exit 1
fi
echo "Electron UI TypeScript compilation successful."
echo

# --- Step 3: Start Python Backend in the background ---
echo "--- Starting Python Backend ---"
(
    cd python_backend || exit
    # Use . for portability instead of source
    . venv/bin/activate
    # Run in a new process group so we can kill it and its children
    setsid python main.py &
    python_pid=$!
    echo "Python backend started in the background with PID: $python_pid"
)
# Give the python server a moment to start up
sleep 3
echo

# --- Step 3: Run the Qt Application in the foreground ---
echo "--- Starting Qt Application ---"
echo "The Qt window will now open."
echo "Click the 'Launch Electron UI' button in the Qt window."
echo "Press Ctrl+C in this terminal to shut down all services."
./qt_core/qt_core

# The script will wait here until the Qt app is closed.
# The cleanup function will be called if you press Ctrl+C.

# Final cleanup in case the Qt app is closed without Ctrl+C
cleanup
