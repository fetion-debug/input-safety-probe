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
    # R4: someone is working in another window. Does a UFO action take the foreground away from them?
    w,h=win.rectangle().width(),win.rectangle().height(); r=win.rectangle(); x,y=(130-r.left)/w,(420-r.top)/h
    import ctypes
    u=ctypes.windll.user32
    def lock(v=None):
        if v is not None: u.SystemParametersInfoW(0x2001,0,ctypes.c_void_p(v),0)
        g=ctypes.c_uint(0); u.SystemParametersInfoW(0x2000,0,ctypes.byref(g),0); return g.value
    for want in (200000,0):
      win.set_focus(); time.sleep(.2); put("fvk",0x7D); put("fdelay",0)
      for name,c in (("coordinate click",lambda:cmd("click_on_coordinates",x=x,y=y)),("control click",click)):
        est=taken=0; stat=[]; seen=set()
        for _ in range(N):
            put("fcmd",4); until(lambda:get("fcmd")==0); time.sleep(.3); seen.add(lock(want)); put("fdelay",0); put("fvk",0x7D); put("fcmd",1); until(lambda:get("fcmd")==0); time.sleep(.65)
            if win32gui.GetForegroundWindow()!=hw("fwin"): continue
            est+=1; s,e=run(c()); time.sleep(.15); stat+=s; taken+=win32gui.GetForegroundWindow()==hw("main_")
        out(case="R4 "+name+" just after the user typed in another window",foreground_lock_ms=sorted(seen),established=est,foreground_taken_from_user=taken,reported={k:stat.count(k) for k in set(stat)})
    # R4b: the target is frozen, so it cannot take the focus; the click point is covered by the user's window
    x2,y2=(450-r.left)/w,(420-r.top)/h; put("fcmd",4); until(lambda:get("fcmd")==0); time.sleep(.6); put("fclicks",0); put("hang",6000); until(lambda:get("hanging")==1); infront=win32gui.GetForegroundWindow()==hw("fwin")
    t=time.time(); s,e=run(cmd("click_on_coordinates",x=x2,y=y2)); dt=time.time()-t; time.sleep(.4); out(case="R4b coordinate click, target frozen, user's window over the point",established=infront,status=s,clicks_landed_in_users_window=get("fclicks"),seconds=round(dt,1),error=e[0])
    until(lambda:get("hanging")==0,10); time.sleep(.5); put("fcmd",5); until(lambda:get("fcmd")==0); win.set_focus(); time.sleep(.6)
    # R5: does a click wait while a second source is moving the mouse?
    d=[]; act=0
    for _ in range(N):
        put("clicks",0); run(click()); time.sleep(.9); put("clicks",0); put("fdelay",250); put("fcmd",6); time.sleep(.35); t=time.perf_counter(); th=threading.Thread(target=lambda:run(click())); th.start()
        hit=until(lambda:get("clicks")>0,6); dt=(time.perf_counter()-t)*1000; busy=get("fcmd")==6; d.append(dt if hit else -1); act+=hit and busy; th.join(); until(lambda:get("fcmd")==0,10)
    out(case="R5 click while a second source keeps moving the mouse",landed_while_other_source_active=act,of=N,ms_from_call=dict(min=round(min(d)),median=round(st.median(d)),max=round(max(d))))
finally:
    put("quit",1); time.sleep(.5); [p.kill() for p in ps]
