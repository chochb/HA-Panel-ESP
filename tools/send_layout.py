"""Send a layout and states to an HA Panel ESP display over the ESPHome API, without Home Assistant (for tests).

usage: send_layout.py HOST LAYOUT.json [STATES.json]
STATES.json: {"light.x": {"state": "on", "attributes": {...}}, ...}
"""
import asyncio
import json
import sys

from aioesphomeapi import APIClient

CHUNK = 900  # characters per API call; the display joins them


async def main(host, layout_path, states_path=None):
    client = APIClient(host, 6053, None)
    await client.connect(login=True)
    _, services = await client.list_entities_services()
    by_name = {s.name: s for s in services}
    layout = json.dumps(json.load(open(layout_path)), ensure_ascii=False, separators=(",", ":"))
    parts = [layout[i:i + CHUNK] for i in range(0, len(layout), CHUNK)] or [""]
    for i, part in enumerate(parts):
        await client.execute_service(by_name["layout"], {"chunk": part, "index": i, "total": len(parts)})
    print(f"layout sent: {len(layout)} bytes in {len(parts)} pieces")
    if states_path:
        for entity, st in json.load(open(states_path)).items():
            await client.execute_service(by_name["state"], {
                "entity": entity, "state": st["state"],
                "attrs": json.dumps(st.get("attributes", {}), ensure_ascii=False)})
        print("states sent")
    await asyncio.sleep(0.5)
    await client.disconnect()


asyncio.run(main(*sys.argv[1:]))
