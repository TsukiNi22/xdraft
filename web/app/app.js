/* xdraft web: the bar, the search, the shortcuts, then the polling */
"use strict";

(function (x, xd) {
    const PERIOD = 1000; /* the files may be edited by hand or by an AI meanwhile */
    const SLOWEST = 15000; /* between two tries when the editor does not answer */
    const OF_THE_PAGE = new Set(["search", "theme"]); /* bound by x.js already */

    function bar() {
        const data = xd.state.data;
        const views = [{ id: "design", label: "Design" }, { id: "map", label: "Map" }];
        const tool = (text, action, extra) => x.button(text, Object.assign({
            title: keysOf(action),
            onclick: () => xd.run(action),
        }, extra));

        x.$("#project").textContent = data.name;
        x.$("#project").title = data.name;
        document.title = `${data.name} - xdraft`;
        x.$("#actions").replaceChildren(
            tool("New", "new", { kind: "primary", disabled: data.map }),
            tool("Undo", "undo", { disabled: !data.canUndo }),
            tool("Redo", "redo", { disabled: !data.canRedo }),
            tool("Export", "export"),
            tool("?", "help", { kind: "ghost", label: "Shortcuts" }));
        x.$("#views").replaceChildren(x.segmented(views, data.map ? "map" : "design",
            id => xd.change({ action: "map", map: id === "map" }), "View"));
    }

    /* The keys of an action, for the tooltip of its button */
    function keysOf(id) {
        const action = xd.state.setup.actions.find(item => item.id === id);

        return action && action.keys.length ? `${action.label} (${action.keys.join(", ")})` : action && action.label;
    }

    async function search() {
        const wanted = xd.state.wanted;

        try {
            const answer = wanted ? await xd.call({ action: "search", text: wanted }) : null;
            if (wanted !== xd.state.wanted) return; /* typed on since */
            xd.state.found = answer && new Set(answer.ids);
        } catch (error) {
            xd.fail(error);
        }
        xd.panels.tree();
        xd.canvas.mark();
    }

    /* Everything, after a new state */
    xd.show = async function () {
        const data = xd.state.data;
        const known = new Set(data.tree.map(line => line.id));

        for (const id of xd.state.chosen)
            if (!known.has(id)) xd.state.chosen.delete(id);
        if (xd.state.selected && !known.has(xd.state.selected)) xd.state.selected = [...xd.state.chosen].pop() || "";
        bar();
        xd.canvas.draw(data.view);
        await search();
        await xd.panels.panel();
    };

    function keys(event) {
        if (event.defaultPrevented || event.isComposing || x.$("dialog[open]")) return;

        const typing = event.target.isContentEditable || /^(input|textarea|select)$/i.test(event.target.tagName);
        for (const action of xd.state.setup.actions) {
            const pressed = !OF_THE_PAGE.has(action.id) && action.keys.find(combo => x.keys.matches(event, combo));
            if (!pressed) continue;
            /* A field keeps its keys, and its own undo */
            if (typing && (!/Ctrl|Alt|^F\d/.test(pressed) || action.id === "undo" || action.id === "redo")) continue;
            event.preventDefault();
            xd.run(action.id);
            return;
        }
        if (!typing && xd.canvas.key(event)) event.preventDefault();
    }

    function themeSwitch() {
        x.$("#theme").replaceChildren(x.themeSwitch());
    }

    let timer = 0;
    let delay = PERIOD;
    let polling = false;

    async function poll() {
        clearTimeout(timer);
        if (polling) return;
        polling = true;

        const answered = await xd.sync();

        polling = false;
        delay = answered ? PERIOD : Math.min(delay * 2, SLOWEST);
        if (!answered && x.$("#link").dataset.state === "lost") xd.link("lost", Math.round(delay / 1000));
        timer = setTimeout(poll, delay);
    }

    /* The network or the screen came back: no wait */
    function wake() {
        delay = PERIOD;
        poll();
    }

    async function start() {
        x.i18n.set("en");
        /* The editor may not answer yet: tried again, never a blank page left */
        for (;;) {
            try {
                xd.state.setup = await xd.request("/api/setup");
                break;
            } catch (error) {
                xd.link(error.ended ? "ended" : "lost");
                if (error.ended) return;
                await new Promise(resolve => setTimeout(resolve, 3000));
            }
        }
        xd.wake = wake;
        x.theme.set(xd.state.setup.theme);
        themeSwitch();
        /* Kept by the editor: the port, so the storage of the page, changes at every start */
        x.theme.onChange(() => {
            themeSwitch();
            xd.call({ action: "theme", mode: x.theme.mode() }).catch(xd.fail);
        });
        x.$("[data-search]").addEventListener("input", event => {
            xd.state.wanted = event.target.value;
            search();
        });
        document.addEventListener("keydown", keys);
        window.addEventListener("online", wake);
        document.addEventListener("visibilitychange", () => {
            if (document.visibilityState === "visible") wake();
        });
        await poll();
    }

    xd.wake = () => location.reload(); /* "Retry now" until the editor answered once */
    start().catch(xd.fail);
})(window.x, window.xd);
