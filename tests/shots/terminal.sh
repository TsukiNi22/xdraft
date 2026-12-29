#!/usr/bin/env bash
# A picture of every view of the terminal editor, under a virtual display
# usage: terminal.sh <program> <work folder> <pictures folder>   (inside xvfb-run; needs xterm, xdotool and ImageMagick)
set -euo pipefail

program=$1
project=$2/demo/shop.xdraft
folder=$3

# One run: <columns>x<rows> <light|dark>
pictures()
{
    local size=$1 theme=$2 background=black foreground=gray90 window pid
    local prefix="tty-$size-$theme"

    if [[ $theme == light ]]; then
        background=white
        foreground=black
    fi
    printf 'theme = "%s"\n' "$theme" > "$XDG_CONFIG_HOME/xdraft/settings.toml"
    xterm -geometry "$size+0+0" -fa 'DejaVu Sans Mono' -fs 11 -bg "$background" -fg "$foreground" \
        -title shots -xrm 'XTerm*allowSendEvents: true' -e "$program" -C "$project" tty &
    pid=$!
    sleep 3
    window=$(xdotool search --name shots | head -n 1)

    take()
    {
        local name=$1
        shift
        if (($#)); then xdotool key --window "$window" --delay 150 "$@"; fi
        sleep 1
        import -window "$window" "$folder/$prefix-$name.png"
    }

    take 01-start
    take 02-element Down Down Down
    take 03-summary e
    take 04-member Escape m
    take 05-link Escape l
    take 06-rename Escape F2
    take 07-delete Escape d
    take 08-checks Escape c
    take 09-proposals Escape p
    take 10-gaps Escape g
    take 11-search Escape slash o r d
    take 12-help Escape question
    xdotool key --window "$window" Escape q
    sleep 1
    kill "$pid" 2> /dev/null || true # the xterm started above, when q did not end it
    wait "$pid" 2> /dev/null || true
}

mkdir -p "$folder" "$XDG_CONFIG_HOME/xdraft"
pictures 80x24 dark
pictures 80x24 light
pictures 160x45 dark
pictures 160x45 light
