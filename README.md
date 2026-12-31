# input-safety-probe
Synthetic Win32 probe: how tagged `SendInput`, low-level hooks, focus changes and OLE drag cancel behave.
It only drives windows it creates itself. It sends real mouse and keyboard input, so run it on a disposable machine only.

`real_ufo.py` drives the same windows through the pinned open-source Microsoft UFO v3.0.10 (MIT), before and after `ufo-v3.0.10-minimal-fix.patch`.
