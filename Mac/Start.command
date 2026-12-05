#!/bin/zsh
cd "${0:A:h}" || exit 1
/usr/bin/python3 notes.py serve || { echo 'Check Tailscale, Python 3 and port 47831. Press Return to close.'; read; }
