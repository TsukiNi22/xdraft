/* xdraft web: what the shortcuts and the buttons do, with their dialogs (the same as the window) */
"use strict";

(function (x, xd) {
    const EDITS = new Set(["new", "summary", "member", "member-del", "link", "unlink", "rename", "delete", "accept"]);
    const ON_SELECTION = new Set(["summary", "member", "member-del", "link", "unlink", "rename", "delete"]);
    const MAP_REFUSAL = "The map is what the code says: edit the design";

    const field = (text, control) => x.h("label", { class: "field" }, x.h("span", { text }), control);
    const input = (value, extra) => x.h("input", Object.assign({ class: "input", type: "text", value, autofocus: true }, extra));
    const select = choices => x.h("select", { class: "select" }, ...choices.map(choice => x.h("option", { value: choice.value, text: choice.text })));

    /* true when accepted: Enter in a field accepts too */
    async function ask(title, body) {
        const form = x.h("div", { class: "stack" }, ...body);

        form.addEventListener("keydown", event => {
            if (event.key !== "Enter" || event.target.tagName === "BUTTON") return;
            event.preventDefault();
            form.closest("dialog").querySelector(".btn.primary").click();
        });
        return await x.modal({
            title,
            body: form,
            actions: [{ label: "Cancel", value: null }, { label: "OK", value: true, kind: "primary" }],
        }) === true;
    }

    async function askText(title, label, value) {
        const control = input(value);

        return await ask(title, [field(label, control)]) ? control.value : null;
    }

    async function askChoice(title, label, texts) {
        const control = select(texts.map((text, index) => ({ value: String(index), text })));

        return await ask(title, [field(label, control)]) ? Number(control.value) : null;
    }

    const typeChoices = types => types.map(type => ({ value: type.name, text: type.title }));
    const edit = async ops => {
        const answer = await xd.change({ action: "edit", ops });

        if (answer && !answer.changed) x.toast("Nothing changed", "", 3000);
        return Boolean(answer);
    };

    xd.create = async function (module) {
        if (xd.state.data.map) {
            x.toast(MAP_REFUSAL, "warn");
            return;
        }

        const id = input(module ? `${module}/` : "");
        const kind = select(typeChoices(xd.state.data.types.nodes));

        if (!await ask("New element", [field("Id: module/name", id), field("Kind", kind)]) || !id.value) return;
        if (await edit({ op: "add", id: id.value, kind: kind.value, summary: "" })) xd.select(id.value);
    };

    /* The selected module, or the one of the selected element */
    function selectedModule() {
        const id = xd.state.selected;
        const line = xd.state.data.tree.find(item => item.id === id);

        if (line && line.kind === "module") return id;
        return id.includes("/") ? id.slice(0, id.lastIndexOf("/")) : "";
    }

    const onElement = {
        summary: async (id, element) => {
            const text = await askText(`Summary of ${id}`, "Summary", element.summary);

            if (text !== null) await edit({ op: "set", id, summary: text });
        },
        member: async id => {
            const text = await askText(`Member of ${id}`, "+ name(arg: Type): Type - summary. The same name and parameter types replace the member", "+ ");

            if (text) await xd.change({ action: "member", id, declaration: text });
        },
        "member-del": async (id, element) => {
            if (!element.members.length) {
                x.toast("It has no member", "");
                return;
            }

            const chosen = await askChoice(`Remove a member of ${id}`, "Member", element.members.map(member => member.text));
            if (chosen !== null) await edit({ op: "member_remove", id, name: element.members[chosen].name, params: element.members[chosen].params });
        },
        link: async id => {
            const kind = select(typeChoices(xd.state.data.types.links));
            const list = x.uid("targets");
            const to = input("", { list });
            const options = xd.state.data.tree.filter(line => line.id !== id).map(line => x.h("option", { value: line.id }));

            if (await ask(`Link from ${id}`, [field("Kind", kind), field("To", to), x.h("datalist", { id: list }, ...options)]) && to.value)
                await edit({ op: "link", id, kind: kind.value, to: to.value });
        },
        unlink: async (id, element) => {
            if (!element.links.length) {
                x.toast("It has no link of its own", "");
                return;
            }

            const chosen = await askChoice(`Remove a link of ${id}`, "Link", element.links.map(link => `${link.kind} ${link.to}`));
            if (chosen !== null) await edit({ op: "unlink", id, kind: element.links[chosen].kind, to: element.links[chosen].to });
        },
        rename: async id => {
            const to = await askText(`Rename or move ${id}`, "New id", id);

            if (to && to !== id && await edit({ op: "rename", id, to })) xd.select(to);
        },
        delete: async id => {
            const op = { op: "remove", id };
            const preview = await xd.call({ action: "preview", ops: op });

            if (await x.confirm({ title: `Remove ${id}?`, text: preview.text, danger: true })) await edit(op);
        },
    };

    async function history(word) {
        const answer = await xd.change({ action: word });

        if (answer && !answer.done) x.toast(`Nothing to ${word}`, "");
    }

    async function decide(accept) {
        const chosen = xd.state.data.proposals.find(item => item.id === xd.state.proposal) || xd.state.data.proposals[0];

        if (!chosen) {
            x.toast("No proposal waiting", "");
            return;
        }
        if (accept) {
            if (await xd.change({ action: "accept", id: chosen.id })) x.toast("Accepted: undo takes it back", "ok");
            return;
        }
        if (await x.confirm({ title: "Reject this proposal?", text: "It is deleted.", danger: true }))
            await xd.change({ action: "reject", id: chosen.id });
    }

    async function scan() {
        const answer = await xd.change({ action: "scan" });
        if (!answer) return;

        x.toast(answer.text, "ok", 8000);
        await xd.panels.show("gaps");
    }

    /* From the map view too: what changes is the design */
    async function acceptGaps() {
        if (!xd.state.gaps.size) {
            x.toast("Choose a gap first", "");
            return;
        }

        const answer = await xd.change({ action: "accept-gaps", ids: [...xd.state.gaps] });
        if (answer) x.toast(answer.changed ? "Accepted: undo takes it back" : "Nothing changed", answer.changed ? "ok" : "");
    }

    /* The WebView of the Android application saves no file: the text is shown, to be copied */
    async function show(file) {
        const text = x.h("textarea", { class: "exported", readonly: true, rows: 12 });

        text.value = file.text;
        const copy = await x.modal({
            title: file.name,
            body: text,
            actions: [{ label: "Close", value: false }, { label: "Copy", value: true, kind: "primary" }],
        });
        if (!copy) return;
        await navigator.clipboard.writeText(file.text);
        x.toast("Copied", "ok");
    }

    function save(file) {
        const url = URL.createObjectURL(new Blob([file.text], { type: "text/plain" }));
        const link = x.h("a", { href: url, download: file.name });

        link.click();
        setTimeout(() => URL.revokeObjectURL(url), 1000);
    }

    /* The file is made by the editor, the browser saves it */
    async function download() {
        const formats = xd.state.setup.formats;
        const chosen = await askChoice("Export", "Format", formats);
        if (chosen === null) return;

        try {
            const file = await xd.call({ action: "export", format: formats[chosen] });

            if (navigator.userAgent.includes("xdraft-app/")) await show(file);
            else save(file);
        } catch (error) {
            xd.fail(error);
        }
    }

    function help() {
        const rows = xd.state.setup.actions.filter(action => action.keys.length).map(action => x.h("tr", null,
            x.h("td", { text: action.label }),
            x.h("td", null, ...action.keys.map(keys => x.h("kbd", { text: keys })))));

        return x.modal({
            title: "Shortcuts",
            body: x.h("div", { class: "table-wrap" }, x.h("table", { class: "table" }, x.h("tbody", null, ...rows))),
            actions: [{ label: "Close", value: null }],
        });
    }

    const general = {
        new: () => xd.create(selectedModule()),
        undo: () => history("undo"),
        redo: () => history("redo"),
        check: () => xd.panels.show("checks"),
        proposals: () => xd.panels.show("proposals"),
        gaps: () => xd.panels.show("gaps"),
        scan,
        "accept-gaps": acceptGaps,
        export: download,
        view: () => xd.change({ action: "map", map: !xd.state.data.map }),
        accept: () => decide(true),
        reject: () => decide(false),
        refresh: () => xd.sync(),
        "tab-next": () => xd.panels.cycle(1),
        "tab-previous": () => xd.panels.cycle(-1),
        help,
    };

    xd.run = async function (action) {
        if (!xd.state.data) return;
        if (xd.state.data.map && EDITS.has(action)) {
            x.toast(MAP_REFUSAL, "warn");
            return;
        }
        if (!ON_SELECTION.has(action)) {
            if (general[action]) await general[action]();
            return;
        }

        const id = xd.state.selected;
        if (!id) {
            x.toast("Select an element first", "");
            return;
        }
        try {
            await onElement[action](id, await xd.call({ action: "element", id }));
        } catch (error) {
            xd.fail(error);
        }
    };
})(window.x, window.xd);
