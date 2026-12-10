from pathlib import Path
from playwright.sync_api import sync_playwright
from PIL import Image
from io import BytesIO
import json, math, time
from datetime import datetime, timezone

base = "http://127.0.0.1:48643"
binary = Path.home()/"Library/Caches/ms-playwright/chromium_headless_shell-1234/chrome-headless-shell-mac-arm64/chrome-headless-shell"
with sync_playwright() as p:
    browser = p.chromium.launch(executable_path=str(binary),args=["--enable-unsafe-swiftshader","--use-angle=swiftshader"])
    page = browser.new_page(viewport={"width":1440,"height":900},device_scale_factor=1)
    errors = []
    page.on("pageerror",lambda ex: errors.append(str(ex)))
    page.goto(base)
    page.wait_for_function("document.querySelector('#status').textContent === '엔진 연결'",timeout=35000)
    print("browser",browser.version,flush=True)
    def frame():
        return page.request.get(base+"/api/frame").json()["frame"]
    def button(identifier, action):
        with page.expect_response(lambda r:r.url.endswith("/api/"+action) and r.status==200) as reply:
            page.locator("#"+identifier).click()
        return reply.value.json()
    def click(button,u,v,kind):
        bounds=page.locator("#engine").bounding_box()
        x,y=bounds["x"]+bounds["width"]*u,bounds["y"]+bounds["height"]*v
        with page.expect_response(lambda r:r.url.endswith("/api/step") and r.status==200) as reply:
            page.mouse.click(x,y,button=button)
        r=reply.value
        action=r.request.post_data_json
        f=r.json()["frame"]
        assert action["kind"]==f["action"]["kind"]==kind
        assert max(abs(action[c]-t) for c,t in zip(["u","v"],[u,v]))<2/min(bounds["height"],bounds["width"])
        print(button,action["u"],action["v"],f["report"]["click_outcome"],f["report"]["tp_outcome"],f["state_hash"],flush=True)
        return f
    button("reset","reset")
    button("snapshot","snapshot")
    f1=click("left",.4500157280430505,.48387635115572647,1)
    assert f1["report"]["click_outcome"]==5 and f1["truth"]["has_walk_target"]
    f2=click("right",.5592670653203827,.4838763511557267,3)
    assert f2["report"]["tp_outcome"]==2
    result=button("replay","replay")
    assert result["hashes"]==[f1["state_hash"],f2["state_hash"]]
    assert frame()["state_hash"]==f2["state_hash"]
    for panel in ["world","engine"]:
        region=page.locator("#"+panel)
        sz=region.bounding_box()
        pasted=Image.open(BytesIO(region.screenshot())).convert("RGB")
        print(panel,sz,pasted.getextrema(),len(pasted.getcolors(2000000)),flush=True)
        assert len(pasted.getcolors(2000000))>20
    assert not errors,errors
    page.screenshot(path="studio-v0.2-throne.png")
    restored=button("restore","restore")
    assert restored["frame"]["truth"]["tick"]=="0" and restored["count"]==0
    page.locator("#play").click()
    page.wait_for_function("Number(JSON.parse(document.querySelector('#truth').textContent).tick) >= 2")
    page.locator("#play").click()
    browser.close()
