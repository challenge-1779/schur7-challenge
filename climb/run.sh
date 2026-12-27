set -eu
export PYTHONDONTWRITEBYTECODE=1
for x in probe ranks slide walk near domain matrix pins;do sh cc "$x"; done
python3 rebuild.py
python3 extend.py
python3 later.py
