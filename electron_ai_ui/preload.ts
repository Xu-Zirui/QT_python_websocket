import { contextBridge, ipcRenderer, IpcRendererEvent } from 'electron';

// Expose a safe, world-isolated API to the renderer process
contextBridge.exposeInMainWorld('electronAPI', {
    /**
     * Send a message to the Qt backend via the main process.
     * @param {string} message The message to send.
     */
    sendToQt: (message: string) => ipcRenderer.send('send-to-qt', message),

    /**
     * Register a callback for messages received from the Qt backend.
     * @param {function(object)} callback The function to call with the received message.
     */
    onReceiveFromQt: (callback: (message: any) => void) => {
        ipcRenderer.on('receive-from-qt', (event: IpcRendererEvent, message: any) => {
            callback(message);
        });
    }
});
