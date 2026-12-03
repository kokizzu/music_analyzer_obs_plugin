"""Read ordered Makefile sections for source-inspection tools (not evaluation)."""
from pathlib import Path
import re


def read_makefile(path, *args, **kwargs):
    path = Path(path)
    text = path.read_text(*args, **kwargs)
    if path.name != 'Makefile' or not re.search(r'^# (?:Ordered Makefile sections|Workflow Makefile modules)', text, re.M):
        return text
    text = re.sub(r'^# (?:Ordered Makefile sections|Workflow Makefile modules)[^\n]*\n', '', text, count=1, flags=re.M)
    text = re.sub(r'^# See make/README\.md\..*\n', '', text, count=1, flags=re.M)
    include = re.compile(r'^include (make/sections/[^\s]+)\n?', re.M)
    return include.sub(lambda match: (path.parent / match.group(1)).read_text(*args, **kwargs), text)
