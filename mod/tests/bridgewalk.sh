# bridgewalk.sh <copies, as 234> <min height> <x z>...: these copies walk along the points one after another; stops as soon as somebody is below the height (has fallen off)
who=$1; low=$2; shift 2
while [ $# -gt 1 ]; do
  for c in $(echo $who | sed 's/./& /g'); do python walk.py $c $1 $2 .9 ${LEG:-5} >/dev/null & done; wait
  p=$(python check4.py 0.05 | cut -d'|' -f1 | grep "copy [$who]"); echo "to $1 $2: $(echo "$p" | sed 's/copy //;s/ at//' | tr '\n' ' ')"
  echo "$p" | tr -d '[],' | awk -v l=$low '$5<l{f=1} END{exit f}' || { echo "somebody fell"; exit 1; }
  shift 2
done
