import { app, BrowserWindow, ipcMain } from 'electron';
import * as path from 'path';
import * as net from 'net';

let mainWindow: BrowserWindow | null;

function createWindow() {
    mainWindow = new BrowserWindow({
        width: 800,
        height: 600,
        frame: false,
        webPreferences: {
            preload: path.join(__dirname, 'preload.js'),
            contextIsolation: true,
            nodeIntegration: false,
        },
    });

    mainWindow.loadFile('index.html');

    mainWindow.on('closed', function () {
        mainWindow = null;
    });

    const client = new net.Socket();
    const port = 12345;
    const host = '127.0.0.1';

    client.connect(port, host, () => {
        console.log('Electron: Connected to Qt server');

        if (!mainWindow) {
            console.error("Electron: mainWindow is not initialized");
            return;
        }
        const handle = mainWindow.getNativeWindowHandle();
        
        let handleId;
        if (handle.length === 8) {
            handleId = handle.readBigUInt64LE().toString();
        } else if (handle.length === 4) {
            handleId = handle.readUInt32LE().toString();
        } else {
            console.error("Electron: Unexpected window handle size:", handle.length);
            return;
        }

        console.log('Electron: Window handle is', handleId);

        const message = {
            type: 'window_handle',
            payload: {
                handle: handleId,
            },
        };
        client.write(JSON.stringify(message));
        console.log('Electron: Sent window handle to Qt.');
    });

    ipcMain.on('send-to-qt', (event, message) => {
        if (client && !client.destroyed) {
            const fullMessage = {
                type: 'chat_message',
                payload: {
                    text: message
                }
            };
            client.write(JSON.stringify(fullMessage));
            console.log(`Electron: Sent to Qt: ${message}`);
        } else {
            console.error('Electron: Cannot send message, not connected to Qt.');
        }
    });

    client.on('data', (data) => {
        try {
            const message = JSON.parse(data.toString());
            console.log('Electron: Received from Qt:', message);
            if (mainWindow) {
                mainWindow.webContents.send('receive-from-qt', message);
            }
        } catch (e) {
            console.error('Electron: Error parsing data from Qt:', e, data.toString());
        }
    });

    client.on('close', () => {
        console.log('Electron: Connection to Qt server closed.');
    });

    client.on('error', (err) => {
        console.error('Electron: TCP Client Error:', err.message);
    });
}

app.whenReady().then(createWindow);

app.on('window-all-closed', function () {
    if (process.platform !== 'darwin') {
        app.quit();
    }
});

app.on('activate', function () {
    if (BrowserWindow.getAllWindows().length === 0) {
        createWindow();
    }
});