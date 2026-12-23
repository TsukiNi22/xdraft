/* xdraft web: the tree of the modules and the panel: details, checks, proposals, gaps */
"use strict";

(function (x, xd) {
    const TABS = ["details", "checks", "proposals", "gaps"];
    const ON_SELECTION = [["summary", "Summary"], ["member", "Add member"], ["member-del", "Remove member"],
        ["link", "Link"], ["unlink", "Unlink"], ["rename", "Rename"], ["delete", "Delete"]];

    /* The ids found and the modules above them */
    function kept() {
        if (!xd.state.found) return null;

        const ids = new Set();
        for (const id of xd.state.found) {
            const parts = id.split("/");

            parts.forEach((_, index) => ids.add(parts.slice(0, index + 1).join("/")));
        }
        return ids;
    }

    function tree() {
        const shown = kept();
        const lines = xd.state.data.tree.filter(line => !shown || shown.has(line.id));

        x.$("#tree").replaceChildren(...lines.map(line => x.h("button", {
            type: "button",
            class: line.kind === "module" ? "module" : "",
            style: `padding-left: calc(var(--pad) + ${line.depth * 14}px)`,
            title: `${line.kind}: ${line.id}`,
            "aria-current": line.id === xd.state.selected ? "page" : undefined,
            "data-line": line.id,
            text: line.name,
            onclick: () => xd.select(line.id),
        })));
    }

    async function details() {
        const id = xd.state.selected;
        const known = xd.state.data.tree.some(line => line.id === id);
        if (!id || !known) return [x.h("p", { class: "muted", text: "No element selected" })];

        const element = await xd.call({ action: "element", id });
        const buttons = xd.state.data.map ? [] : ON_SELECTION.map(([action, text]) => x.button(text, {
            kind: action === "delete" ? "danger" : "",
            onclick: () => xd.run(action),
        }));

        return [x.h("pre", { text: element.details }), x.h("div", { class: "row" }, ...buttons)];
    }

    function checks() {
        const findings = xd.state.data.findings;
        if (!findings.length) return [x.h("p", { class: "muted", text: "No finding" })];

        const tone = severity => severity === "error" ? "danger" : severity === "warning" ? "warn" : "";
        const rows = findings.map(finding => x.h("tr", { title: finding.code ? `${finding.code}: ${finding.message}` : finding.message },
            x.h("td", null, x.h("span", { class: `badge ${tone(finding.severity)}`, text: finding.severity })),
            x.h("td", null, finding.element ? x.h("button", { type: "button", text: finding.element, onclick: () => xd.select(finding.element) }) : null),
            x.h("td", { text: finding.message })));

        return [x.h("div", { class: "table-wrap" }, x.h("table", { class: "table" }, x.h("tbody", null, ...rows)))];
    }

    function proposals() {
        const list = xd.state.data.proposals;
        if (!list.length) return [x.h("p", { class: "muted", text: "No proposal waiting" })];

        const chosen = list.find(proposal => proposal.id === xd.state.proposal) || list[0];
        xd.state.proposal = chosen.id;
        return [
            ...list.map(proposal => x.h("button", {
                type: "button",
                class: "btn proposal",
                "aria-pressed": String(proposal === chosen),
                text: `${proposal.summary || proposal.id} (${proposal.author})`,
                onclick: () => {
                    xd.state.proposal = proposal.id;
                    panel();
                },
            })),
            x.h("pre", { text: chosen.changes }),
            x.h("div", { class: "row" },
                x.button("Accept", { kind: "primary", disabled: xd.state.data.map, onclick: () => xd.run("accept") }),
                x.button("Reject", { kind: "danger", onclick: () => xd.run("reject") })),
        ];
    }

    /* The view that has the element: a gap may be about one that only the other has */
    async function reveal(id) {
        if (!xd.state.data.tree.some(line => line.id === id) && !await xd.change({ action: "map", map: !xd.state.data.map })) return;
        xd.select(id);
    }

    function gaps() {
        const list = xd.state.data.gaps;
        const scan = x.button("Scan the code", { onclick: () => xd.run("scan") });
        if (!list.length) return [x.h("p", { class: "muted", text: "No gap: the design and the map agree" }), x.h("div", { class: "row" }, scan)];

        /* A gap that is gone is not chosen any more */
        const chosen = xd.state.gaps = new Set(list.map(gap => gap.id).filter(id => xd.state.gaps.has(id)));
        const rows = list.map(gap => x.h("tr", { title: `${gap.code}: ${gap.message}` },
            x.h("td", null, x.h("input", {
                type: "checkbox",
                checked: chosen.has(gap.id),
                "aria-label": `Choose: ${gap.message}`,
                onchange: event => {
                    if (event.target.checked) chosen.add(gap.id);
                    else chosen.delete(gap.id);
                },
            })),
            x.h("td", null, x.h("button", { type: "button", text: gap.element, onclick: () => reveal(gap.element) })),
            x.h("td", { text: gap.message })));
        const accept = x.button("Accept", { kind: "primary", onclick: () => xd.run("accept-gaps") });

        return [x.h("div", { class: "table-wrap" }, x.h("table", { class: "table" }, x.h("tbody", null, ...rows))),
            x.h("div", { class: "row" }, scan, accept)];
    }

    let drawn = 0; /* a slower answer of an older draw is dropped */

    async function panel() {
        const data = xd.state.data;
        const turn = ++drawn;
        const titles = { details: "Details", checks: `Checks (${data.findings.length})`, proposals: `Proposals (${data.proposals.length})`, gaps: `Gaps (${data.gaps.length})` };
        const bar = x.segmented(TABS.map(id => ({ id, label: titles[id] })), xd.state.tab, id => {
            xd.state.tab = id;
            panel();
        }, "Panel");

        try {
            const lists = { checks, proposals, gaps };
            const content = lists[xd.state.tab] ? lists[xd.state.tab]() : await details();

            if (turn === drawn) x.$("#panel").replaceChildren(bar, ...content);
        } catch (error) {
            xd.fail(error);
        }
    }

    function show(tab) {
        xd.state.tab = tab;
        return panel();
    }

    function cycle(step) {
        return show(TABS[(TABS.indexOf(xd.state.tab) + step + TABS.length) % TABS.length]);
    }

    xd.panels = { tree, panel, show, cycle };

    xd.select = function (id) {
        if (id === xd.state.selected) return;
        xd.state.selected = id;
        for (const line of x.$$("#tree [data-line]")) {
            if (line.dataset.line === id) line.setAttribute("aria-current", "page");
            else line.removeAttribute("aria-current");
        }
        xd.canvas.mark();
        if (id) xd.state.tab = "details";
        panel();
    };
})(window.x, window.xd);
