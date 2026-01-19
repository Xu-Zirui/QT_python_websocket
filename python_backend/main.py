import asyncio
import json
from fastapi import FastAPI, WebSocket, WebSocketDisconnect
from fastapi.middleware.cors import CORSMiddleware
import uvicorn

app = FastAPI()

# Allow all origins for simplicity
app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],
    allow_credentials=True,
    allow_methods=["*"],
    allow_headers=["*"],
)

import asyncio

import json

from fastapi import FastAPI, WebSocket, WebSocketDisconnect

from fastapi.middleware.cors import CORSMiddleware

import uvicorn



app = FastAPI()



# Allow all origins for simplicity

app.add_middleware(

    CORSMiddleware,

    allow_origins=["*"],

    allow_credentials=True,

    allow_methods=["*"],

    allow_headers=["*"],

)



# --- Connection Manager for WebSockets ---

class ConnectionManager:

    def __init__(self):

        self.active_connections: list[WebSocket] = []



    async def connect(self, websocket: WebSocket):

        await websocket.accept()

        self.active_connections.append(websocket)



    def disconnect(self, websocket: WebSocket):

        if websocket in self.active_connections:

            self.active_connections.remove(websocket)



    async def broadcast(self, message: str):

        for connection in self.active_connections:

            await connection.send_text(message)



# Manager for Electron clients

electron_manager = ConnectionManager()

# Manager for the Qt client

qt_manager = ConnectionManager()





# --- WebSocket Endpoint for Qt ---



@app.websocket("/ws/qt")

async def qt_websocket_endpoint(websocket: WebSocket):

    await qt_manager.connect(websocket)

    print("WS: Qt client connected.")

    try:

        while True:

            # Wait for a message from Qt

            data = await websocket.receive_text()

            print(f"WS: Message from Qt: {data}")

            # Forward it to all Electron clients

            await electron_manager.broadcast(data)

    except WebSocketDisconnect:

        qt_manager.disconnect(websocket)

        print("WS: Qt client disconnected.")

    except Exception as e:

        print(f"WS (Qt) Error: {e}")





# --- WebSocket Endpoint for Electron ---



@app.websocket("/ws")

async def electron_websocket_endpoint(websocket: WebSocket):

    await electron_manager.connect(websocket)

    print("WS: Electron client connected.")

    try:

        while True:

            # Wait for a message from Electron

            data = await websocket.receive_text()

            print(f"WS: Message from Electron: {data}")

            # Forward it to the Qt client

            await qt_manager.broadcast(data)

    except WebSocketDisconnect:

        electron_manager.disconnect(websocket)

        print("WS: Electron client disconnected.")

    except Exception as e:

        print(f"WS (Electron) Error: {e}")





# --- Server Lifecycle ---



async def main():

    """Runs the Uvicorn server for FastAPI."""

    config = uvicorn.Config("main:app", host="127.0.0.1", port=5000, log_level="info")

    server = uvicorn.Server(config)

    await server.serve()



if __name__ == "__main__":

    try:

        asyncio.run(main())

    except KeyboardInterrupt:

        print("MAIN: Shutting down.")
