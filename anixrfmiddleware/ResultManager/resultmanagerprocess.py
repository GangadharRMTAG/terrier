# Temporary hack to allow imports from the Common directory.
# Eventually, we should set the python import paths via a launch script.
import sys
from pathlib import Path
sys.path.append(str(Path(__file__).resolve().parent.parent) + "/Common")

import asyncio
from xrfmiddlewareprocess import XrfMiddlewareProcess

class ResultManagerProcess(XrfMiddlewareProcess):
    def __init__(self, port):
        super().__init__(port)
        self.processName = "ResultManager"

    async def message_handler(self, message):
        print(f"{self.processName} got message: {message}")
        # Do RM-specific processing here
        return message

if __name__ == "__main__":
    process = ResultManagerProcess(8860)
    process.start()
