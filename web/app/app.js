/* xdraft web: the bar, the search, the shortcuts, then the polling */
"use strict";

(function (x, xd) {
    const PERIOD = 1000; /* the files may be edited by hand or by an AI meanwhile */
    const OF_THE_PAGE = new Set(["search", "theme"]); /* bound by x.js already */

    function bar() {
        const data = xd.state.data;
        const views = [{ id: "design", label: "Design" }, { id: "map", label: "Map" }];

        x.$("#project").textContent = data.name;
        document.title = `${data.name} - xdraft`;
        x.$("#actions").replaceChildren(
            x.button("New", { kind: "primary", disabled: data.map, onclick: () => xd.run("new") }),
            x.button("Undo", { disabled: !data.canUndo || data.map, onclick: () => xd.run("undo") }),
            x.button("Redo", { disabled: !data.canRedo || data.map, onclick: () => xd.run("redo") }),
            x.button("Export", { onclick: () => xd.run("export") }),
            x.button("?", { kind: "ghost", label: "Shortcuts", onclick: () => xd.run("help") }));
        x.$("#views").replaceChildren(x.segmented(views, data.map ? "map" : "design",
            id => xd.change({ action: "map", map: id === "map" }), "View"));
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

        if (xd.state.selected && !data.tree.some(line => line.id === xd.state.selected)) xd.state.selected = "";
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
    }

    function themeSwitch() {
        x.$("#theme").replaceChildren(x.themeSwitch());
    }

    async function start() {
        x.i18n.set("en");
        xd.state.setup = await xd.request("/api/setup");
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
        const poll = async () => {
            await xd.sync();
            setTimeout(poll, PERIOD);
        };
        await poll();
    }

    start().catch(xd.fail);
})(window.x, window.xd);
