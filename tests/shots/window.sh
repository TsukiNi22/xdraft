#!/usr/bin/env bash
# A picture of every view of the window editor, under a virtual display
# usage: window.sh <program> <work folder> <pictures folder>   (inside xvfb-run; needs xdotool and ImageMagick)
set -euo pipefail

program=$1
work=$2
folder=$3

# One run: <width> <height> <light|dark> <demo|welcome>
pictures()
{
    local width=$1 height=$2 theme=$3 start=$4 pid window
    local prefix="gui-${width}x$height-$theme" words=()

    if [[ $start == demo ]]; then words=(-C "$work/demo/shop.xdraft"); fi
    {
        printf 'theme = "%s"\n[window]\nwidth = %s\nheight = %s\nmaximized = false\n' "$theme" "$width" "$height"
    } > "$XDG_CONFIG_HOME/xdraft/settings.toml"
    (cd "$work" && exec "$program" "${words[@]}" gui) > "$folder/$prefix-app.log" 2>&1 &
    pid=$!
    sleep 4
    gone=0
    window=$(xdotool search --sync --onlyvisible --pid "$pid" | tail -n 1)

    # The whole screen: a dialog is a window of its own
    take()
    {
        local name=$1
        shift
        if ((gone)); then return; fi
        if (($#)); then
            xdotool windowactivate --sync "$window" 2> /dev/null || xdotool windowfocus "$window" || true
            xdotool key --delay 200 "$@"
        fi
        sleep 1
        import -window root -crop "${width}x$height+0+0" "$folder/$prefix-$name.png"
        if ! kill -0 "$pid" 2> /dev/null; then
            gone=1
            echo "$prefix-$name: the editor is gone"
        fi
    }

    xdotool windowmove "$window" 0 0
    if [[ $start == welcome ]]; then
        take 00-welcome
    else
        take 01-start
        take 02-element Tab Down Down Down
        take 03-summary ctrl+e
        take 04-member Escape ctrl+m
        take 05-link Escape ctrl+l
        take 06-rename Escape F2
        take 07-delete Escape Delete
        take 08-export Escape ctrl+shift+e
        take 09-checks Escape F7
        take 10-proposals F6
        take 11-gaps F8
        take 12-map F4
        take 13-help F4 F1
        take 14-new Escape ctrl+n
        take 15-all Escape ctrl+a
        take 16-zoomed Escape ctrl+plus ctrl+plus ctrl+plus
    fi
    kill "$pid" 2> /dev/null || true # the editor started above
    local status=0
    wait "$pid" 2> /dev/null || status=$?
    cat "$folder/$prefix-app.log"
    if ((gone)); then
        echo "$prefix: the editor ended with $status"
        broken=1
    fi
}

broken=0
mkdir -p "$folder" "$XDG_CONFIG_HOME/xdraft"
for theme in light dark; do
    pictures 900 600 "$theme" demo
    pictures 1600 1000 "$theme" demo
    pictures 900 600 "$theme" welcome
done
exit "$broken"
