import asyncio
from xrfwebsocketserver import XrfWebSocketServer

class XrfMiddlewareProcess:
    def __init__(self, port):
        self._server = XrfWebSocketServer(port)
        self._server.message_handler = self.message_handler
        self.processName = "XrfMiddlewareProcess"

    def start(self):
        asyncio.run(self._server.start())

    async def message_handler(self, message):
        print(f"{self.processName} got message: {message}")
        return message


if __name__ == "__main__":
    process = XrfMiddlewareProcess(8860)
    process.start()
