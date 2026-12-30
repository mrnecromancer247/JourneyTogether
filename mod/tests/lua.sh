#!/bin/sh
# ./lua.sh <copy> '<lua code>'  (variables: game, input, function out(...))
D="$(dirname "$0")/../../runtime"; printf '%s' "$2" > $D/cmd$1.tmp && mv $D/cmd$1.tmp $D/cmd$1.lua
