import asyncio, websockets

async def main():
    async with websockets.connect("ws://localhost:8000/user_query") as ws:
        await ws.send("How to create viral videos?")
        while True:
            try:
                print(await asyncio.wait_for(ws.recv(), timeout=60), end="", flush=True)
            except asyncio.TimeoutError:
                break

asyncio.run(main())
