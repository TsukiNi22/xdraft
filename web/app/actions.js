/* xdraft web: what the shortcuts and the buttons do, with their dialogs (the same as the window) */
"use strict";

(function (x, xd) {
    const EDITS = new Set(["new", "summary", "member", "member-del", "link", "unlink", "rename", "delete", "accept"]);
    const ON_SELECTION = new Set(["summary", "member", "member-del", "link", "unlink", "rename", "delete"]);
    const MAP_REFUSAL = "The map is what the code says: edit the design";

    const field = (text, control) => x.h("label", { class: "field" }, x.h("span", { text }), control);
    const input = (value, extra) => x.h("input", Object.assign({ class: "input", type: "text", value, autofocus: true, autocomplete: "off", spellcheck: false }, extra));
    const select = choices => x.h("select", { class: "select" }, ...choices.map(choice => x.h("option", { value: choice.value, text: choice.text })));
    const CONFLICT = /changed by someone else/;

    /* A dialog that stays until `send` succeeds: a refusal or a cut never loses what was typed.
       true when it did. Enter saves, Shift+Enter is a new line */
    async function form(title, body, send, label = "OK", cancel = "Cancel") {
        const box = x.h("div", { class: "stack" }, ...body);
        const problem = x.h("p", { class: "problem", role: "alert", hidden: true });
        const ok = x.h("button", { type: "button", class: "btn primary", text: label });
        let done = false;
        let busy = false;

        box.append(problem);
        const closed = x.modal({ title, body: box, actions: [{ label: cancel, value: null }] });
        const dialog = box.closest("dialog");

        const submit = async () => {
            if (busy) return;
            busy = true;
            ok.disabled = true;
            ok.textContent = "Sending...";
            problem.hidden = true;
            try {
                await send();
                done = true;
                dialog.close();
            } catch (error) {
                problem.textContent = error.message;
                problem.hidden = false;
            } finally {
                busy = false;
                ok.disabled = false;
                ok.textContent = label;
            }
        };
        ok.addEventListener("click", submit);
        box.addEventListener("keydown", event => {
            if (event.key !== "Enter" || event.shiftKey || event.isComposing || event.target.tagName === "BUTTON") return;
            event.preventDefault();
            submit();
        });
        dialog.querySelector(".modal-actions").append(ok);
        const first = box.querySelector("[autofocus]");
        if (first) first.focus();
        await closed;
        return done;
    }

    async function askChoice(title, label, texts) {
        const control = select(texts.map((text, index) => ({ value: String(index), text })));
        const accepted = await x.modal({
            title,
            body: x.h("div", { class: "stack" }, field(label, control)),
            actions: [{ label: "Cancel", value: null }, { label: "OK", value: true, kind: "primary" }],
        });

        return accepted ? Number(control.value) : null;
    }

    const typeChoices = types => types.map(type => ({ value: type.name, text: type.title }));

    /* One change and what it gives shown. Throws when refused or not answered */
    async function apply(action) {
        const answer = await xd.call(action);

        await xd.sync();
        if (answer && answer.changed === false) x.toast("Nothing changed", "", 3000);
        return answer;
    }

    const edit = ops => apply({ action: "edit", ops });

    xd.apply = apply;

    xd.create = async function (module) {
        if (xd.state.data.map) {
            x.toast(MAP_REFUSAL, "warn");
            return;
        }

        const id = input(module ? `${module}/` : "", { placeholder: "module/Name" });
        const kind = select(typeChoices(xd.state.data.types.nodes));
        const add = async () => {
            if (!id.value.trim()) throw new Error("Give it a name");
            await edit({ op: "add", id: id.value.trim(), kind: kind.value, summary: "" });
        };

        if (await form("New element", [field("Id: module/name", id), field("Kind", kind)], add, "Add")) xd.select(id.value.trim());
    };

    /* The selected module, or the one of the selected element */
    function selectedModule() {
        const id = xd.state.selected;
        const line = xd.state.data.tree.find(item => item.id === id);

        if (line && line.kind === "module") return id;
        return id.includes("/") ? id.slice(0, id.lastIndexOf("/")) : "";
    }

    /* The chosen ids, without those a chosen module holds already */
    const tops = () => [...xd.state.chosen].filter(id => ![...xd.state.chosen].some(other => id.startsWith(`${other}/`)));

    async function remove(ids) {
        const ops = ids.map(id => ({ op: "remove", id }));
        const preview = await xd.call({ action: "preview", ops });
        const title = ids.length === 1 ? `Remove ${ids[0]}?` : `Remove ${ids.length} elements?`;

        if (await x.confirm({ title, text: preview.text, danger: true })) await edit(ops);
    }

    const onElement = {
        summary: async (id, element) => {
            const control = x.h("textarea", { class: "input", rows: 4, autofocus: true });
            const theirs = x.h("pre", { class: "theirs", hidden: true });
            let was = element.summary;

            control.value = element.summary;
            await form(`Summary of ${id}`, [control, theirs], async () => {
                try {
                    await apply({ action: "edit", ops: { op: "set", id, summary: control.value }, was: { id, summary: was } });
                } catch (error) {
                    if (!CONFLICT.test(error.message)) throw error;
                    /* Theirs is shown: saving again replaces it, knowingly */
                    was = (await xd.call({ action: "element", id })).summary;
                    theirs.textContent = was || "(empty)";
                    theirs.hidden = false;
                    throw new Error(`${error.message}. Theirs is below: save again to replace it with yours`);
                }
            }, "Save");
        },
        member: async (id, element) => {
            const control = input("+ ", { placeholder: "+ name(arg: Type): Type - summary" });
            const which = select([{ value: "", text: "A new member" },
                ...element.members.map((member, index) => ({ value: String(index), text: member.text }))]);
            const rows = [field("+ name(arg: Type): Type - summary", control)];

            which.addEventListener("change", () => {
                control.value = which.value === "" ? "+ " : element.members[Number(which.value)].text;
                control.focus();
            });
            if (element.members.length) rows.unshift(field("Member", which));
            await form(`Member of ${id}`, rows, async () => {
                const action = { action: "member", id, declaration: control.value };
                const old = element.members[Number(which.value)];

                if (which.value !== "" && old) Object.assign(action, { replaces: { name: old.name, params: old.params }, was: { id, member: old.text } });
                await apply(action);
            }, "Save");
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
            const to = input("", { list, placeholder: "module/Name" });
            const options = xd.state.data.tree.filter(line => line.id !== id).map(line => x.h("option", { value: line.id }));
            /* Two selected: the other one is the target */
            const other = [...xd.state.chosen].find(chosen => chosen !== id);

            to.value = other || "";
            await form(`Link from ${id}`, [field("Kind", kind), field("To", to), x.h("datalist", { id: list }, ...options)], async () => {
                if (!to.value.trim()) throw new Error("Choose what it links to");
                await edit({ op: "link", id, kind: kind.value, to: to.value.trim() });
            }, "Link");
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
            const to = input(id);
            const rename = async () => {
                const name = to.value.trim();

                if (name && name !== id) await edit({ op: "rename", id, to: name });
            };

            if (await form(`Rename or move ${id}`, [field("New id", to)], rename, "Rename") && to.value.trim())
                xd.select(to.value.trim());
        },
        delete: () => remove(tops()),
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
        const copy = async () => {
            try {
                await navigator.clipboard.writeText(file.text);
            } catch (error) {
                text.select();
                throw new Error("The copy was refused: the text is selected, copy it by hand");
            }
            x.toast("Copied", "ok");
        };

        text.value = file.text;
        await form(file.name, [text], copy, "Copy", "Close");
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

    /* What the drawing does by itself */
    const DRAWING = [
        ["New element here", "Double-click"],
        ["Select several", "Shift+click", "drag a rectangle"],
        ["Select all", "Ctrl+A"],
        ["Select nothing", "Escape"],
        ["Move the selection", "Arrows", "Shift+Arrows"],
        ["Zoom", "Ctrl+wheel", "Ctrl+=", "Ctrl+-", "Ctrl+0"],
        ["Pan", "middle button drag"],
        ["New line in a text", "Shift+Enter"],
    ];

    function help() {
        const row = (label, keys) => x.h("tr", null,
            x.h("td", { text: label }),
            x.h("td", null, ...keys.map(key => x.h("kbd", { text: key }))));
        const rows = [
            ...xd.state.setup.actions.filter(action => action.keys.length).map(action => row(action.label, action.keys)),
            ...DRAWING.map(([label, ...keys]) => row(label, keys)),
        ];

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
        try {
            if (!ON_SELECTION.has(action)) {
                if (general[action]) await general[action]();
                return;
            }

            const id = xd.state.selected;
            if (!id) {
                x.toast("Select an element first", "");
                return;
            }
            await onElement[action](id, action === "delete" ? null : await xd.call({ action: "element", id }));
        } catch (error) {
            xd.fail(error);
        }
    };
})(window.x, window.xd);
