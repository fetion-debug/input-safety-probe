"""Real Windows, real pywinauto 0.6.8 / pyautogui 0.9.54, real Microsoft UFO v3.0.10 command path, real button.
Usage: real_ufo.py <ufo_root> <label> <w11probe.exe>.   The target process keeps the counters; UFO never reads them."""
import sys, os, mmap, struct, subprocess, time, json, asyncio, logging, warnings, threading, statistics as st
root, label, exe = sys.argv[1:4]; exe=os.path.abspath(exe); os.chdir(root); sys.path.insert(0, os.getcwd()); warnings.simplefilter("ignore")
F="ready fready clicks drops cancels dragging drags hang hanging quit cover lostfg stray fcmd fdelay fvk nlog lastret fclicks".split()
H="main_ btn src dst fwin".split(); QOFF=(len(F)*4+7)//8*8
m=mmap.mmap(-1, QOFF+40+24*40000+64, tagname="Local\\w11probe")
def get(n): return struct.unpack_from("<i",m,F.index(n)*4)[0]
def put(n,v): struct.pack_into("<i",m,F.index(n)*4,v)
def hw(n): return struct.unpack_from("<q",m,QOFF+H.index(n)*8)[0]
def until(f,t=8):
    e=time.time()+t
    while time.time()<e:
        if f(): return True
        time.sleep(.01)
    return bool(f())
ps=[subprocess.Popen([exe,r]) for r in ("target","foreign")]
def out(**k): print(json.dumps(dict(ufo=label,**k),ensure_ascii=True),flush=True)
try:
    assert until(lambda:get("ready") and get("fready"),15),"windows not ready"
    import win32gui, pyautogui
    from pywinauto import Desktop
    logging.disable(logging.CRITICAL)
    from ufo.client.computer import CommandRouter, ComputerManager
    from ufo.client.mcp.mcp_server_manager import MCPServerManager
    import ufo.client.mcp.local_servers as LS; LS.load_all_servers()
    S=sys.modules["ufo.client.mcp.local_servers.ui_mcp_server"]
    from aip.messages import Command
    win=Desktop(backend="uia").window(handle=hw("main_")).wrapper_object(); b=Desktop(backend="uia").window(handle=hw("btn")).wrapper_object()
    state=S.UIServerState(); state.selected_app_window=win; state.puppeteer=S.AppPuppeteer("w11probe target","w11probe.exe"); state.control_dict={"1":b}
    CFG={"mcp":{"AppAgent":{"default":{"data_collection":[],"action":[{"namespace":"AppUIExecutor","type":"local","start_args":[],"reset":False}]}}}}
    R=CommandRouter(ComputerManager(CFG,MCPServerManager()))
    def cmd(t,**p): return Command(tool_name=t,parameters=p,tool_type="action")
    def run(*c):
        r=asyncio.run(R.execute("AppAgent","w11probe",None,list(c))); return [x.status.value for x in r],[str(x.error or "")[:110] for x in r]
    click=lambda n="go":cmd("click_input",id="1",name=n)
    out(env=sys.getwindowsversion()[:3],python=sys.version.split()[0],button=b.element_info.name,foreground=win32gui.GetForegroundWindow()==hw("main_"))
    N=10; ok=0; put("clicks",0)
    for _ in range(N): s,_e=run(click()); ok+=s==["success"]; time.sleep(.65)
    out(case="R0 normal click",reported_success=ok,of=N,real_clicks=get("clicks"))
    put("cover",1); until(lambda:get("cover")==2); time.sleep(.2); put("clicks",0); ok=0
    for _ in range(N): s,_e=run(click()); ok+=s==["success"]; time.sleep(.65)
    out(case="R1 button covered by another window",reported_success=ok,of=N,real_clicks=get("clicks")); put("cover",3); until(lambda:get("cover")==0)
    win32gui.EnableWindow(hw("btn"),False); put("clicks",0); s,e=run(click()); time.sleep(.3); out(case="R2 disabled button (control)",status=s,real_clicks=get("clicks"),error=e[0]); win32gui.EnableWindow(hw("btn"),True); time.sleep(.6)
    put("clicks",0); s,e=run(click("Cancel")); time.sleep(.3); out(case="R3 asked for 'Cancel', id points to 'go'",status=s,real_clicks=get("clicks"),error=e[0]); time.sleep(.6)
    # R4: another window is in front of the clicked point and the target refuses focus
    w,h=win.rectangle().width(),win.rectangle().height(); r=win.rectangle(); x,y=(450-r.left)/w,(420-r.top)/h
    put("fclicks",0); win32gui.EnableWindow(hw("main_"),False); put("fcmd",4); until(lambda:get("fcmd")==0); time.sleep(.4); infront=win32gui.GetForegroundWindow()==hw("fwin")
    s,e=run(cmd("click_on_coordinates",x=x,y=y)); time.sleep(.4)
    out(case="R4 coordinate click while someone else's window is in front",other_window_was_in_front=infront,status=s,clicks_landed_in_other_window=get("fclicks"),error=e[0])
    win32gui.EnableWindow(hw("main_"),True); put("fcmd",5); until(lambda:get("fcmd")==0); time.sleep(.6)
    # R5: does a click wait while a second source is moving the mouse?
    d=[]; act=0
    for _ in range(N):
        put("clicks",0); run(click()); time.sleep(.9); put("clicks",0); put("fdelay",250); put("fcmd",6); time.sleep(.35); t=time.perf_counter(); th=threading.Thread(target=lambda:run(click())); th.start()
        hit=until(lambda:get("clicks")>0,6); dt=(time.perf_counter()-t)*1000; busy=get("fcmd")==6; d.append(dt if hit else -1); act+=hit and busy; th.join(); until(lambda:get("fcmd")==0,10)
    out(case="R5 click while a second source keeps moving the mouse",landed_while_other_source_active=act,of=N,ms_from_call=dict(min=round(min(d)),median=round(st.median(d)),max=round(max(d))))
finally:
    put("quit",1); time.sleep(.5); [p.kill() for p in ps]
