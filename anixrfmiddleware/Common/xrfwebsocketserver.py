import asyncio
from websockets.asyncio.server import serve

class XrfWebSocketServer:
    def __init__(self, port):
        self.processName = "XrfWebSocketServer"
        self.port = port
        self.message_handler = None

    async def handler(self, websocket):
        async for message in websocket:
            # await websocket.send(f"Echo: {message}")
            if self.message_handler:
                response = await self.message_handler(message)
                await websocket.send(response)

    async def start(self):
        async with serve(self.handler, "localhost", self.port):
            print(f"{self.processName} started, listening on port {self.port}")
            await asyncio.Future()  # run forever

async def msg_handler(message):
    print(f"Got message: {message}")
    return message

if __name__ == "__main__":
    server = XrfWebSocketServer(8860)
    server.message_handler = msg_handler
    asyncio.run(server.start())
