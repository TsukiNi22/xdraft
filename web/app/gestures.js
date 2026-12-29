/* xdraft web: what the mouse, the fingers and the keys do on the drawing, the names typed on it */
"use strict";

(function (x, xd) {
    const MODULE = "/"; /* between the parts of an id */
    const SMALL = 4; /* px: under it a press is a click, not a drag */
    const NUDGE = { one: 10, far: 50 };
    const ARROWS = { ArrowLeft: [-1, 0], ArrowRight: [1, 0], ArrowUp: [0, -1], ArrowDown: [0, 1] };
    const KIND = "xdraft.kind"; /* the last one typed */
    const host = x.$("#canvas");
    let drag = null; /* <what: move | band | pan, ...> */
    let pinch = null;

    const view = () => xd.state.data.view;
    const inside = (id, ids) => ids.some(top => id === top || id.startsWith(top + MODULE));
    /* The chosen ids, without those a chosen module holds already */
    const tops = () => [...xd.state.chosen].filter(id => !inside(id, [...xd.state.chosen].filter(other => other !== id)));

    function pointOf(event) {
        const svg = xd.canvas.svg();

        return new DOMPoint(event.clientX, event.clientY).matrixTransform(svg.getScreenCTM().inverse());
    }

    /* The deepest module at a point, "" for the root */
    function moduleAt(point) {
        const holding = view().frames.filter(f => point.x >= f.area.x && point.x <= f.area.x + f.area.width
            && point.y >= f.area.y && point.y <= f.area.y + f.area.height);

        holding.sort((a, b) => b.depth - a.depth);
        return holding.length ? holding[0].id : "";
    }

    /* A module drags what it holds, the edges follow */
    function moveBy(ids, dx, dy) {
        const svg = xd.canvas.svg();
        const areas = new Map();

        for (const item of [...view().frames, ...view().boxes]) {
            const shift = inside(item.id, ids);

            areas.set(item.id, shift ? { ...item.area, x: item.area.x + dx, y: item.area.y + dy } : item.area);
        }
        for (const node of svg.querySelectorAll("[data-id]")) {
            if (inside(node.dataset.id, ids)) node.setAttribute("transform", `translate(${dx} ${dy})`);
        }
        svg.querySelectorAll(".edge").forEach((group, index) => {
            const edge = view().edges[index];
            const from = areas.get(edge.from);
            const to = areas.get(edge.to);

            if (!from || !to || (!inside(edge.from, ids) && !inside(edge.to, ids))) return;
            xd.canvas.drawEdge(group, edge, xd.canvas.border(from, xd.canvas.centerOf(to)), xd.canvas.border(to, xd.canvas.centerOf(from)));
        });
    }

    async function move(ids, dx, dy) {
        const moved = await xd.change({ action: "move", ids, dx, dy });

        if (!moved) xd.canvas.draw(view()); /* put back */
    }

    function press(event) {
        if (event.target.closest(".naming")) return;

        const svg = xd.canvas.svg();
        const node = event.target.closest("[data-id]");
        const adding = event.shiftKey || event.ctrlKey || event.metaKey;
        const touch = event.pointerType === "touch";

        if (document.activeElement && document.activeElement !== document.body) document.activeElement.blur();
        if (event.button === 1) { /* the middle button pans */
            event.preventDefault();
            drag = { what: "pan", x: event.clientX + host.scrollLeft, y: event.clientY + host.scrollTop, pointer: event.pointerId };
            return;
        }
        if (event.button !== 0 || !svg) return;

        /* A finger pans the drawing: it selects when lifted where it was put, the rectangle is for the mouse and the pen */
        const chosen = node ? node.dataset.id : "";
        if (touch && !adding && !(chosen && xd.state.chosen.has(chosen))) {
            drag = { what: "tap", id: chosen, pointer: event.pointerId };
            return;
        }
        if (!node) {
            if (!adding) xd.select("");
            if (!touch) drag = { what: "band", from: pointOf(event), adding, pointer: event.pointerId };
            return;
        }

        const id = node.dataset.id;
        if (adding) {
            xd.toggle(id);
            return;
        }
        if (!xd.state.chosen.has(id)) xd.select(id);
        drag = { what: "move", id, from: pointOf(event), dx: 0, dy: 0, pointer: event.pointerId };
    }

    function follow(event) {
        if (drag && event.pointerType !== "touch" && !event.buttons) release(event, false); /* released outside */
        if (!drag || drag.what === "tap") return; /* a finger which pans cancels its tap */

        if (drag.what === "pan") {
            host.scrollLeft = drag.x - event.clientX;
            host.scrollTop = drag.y - event.clientY;
            return;
        }

        const at = pointOf(event);
        const dx = at.x - drag.from.x;
        const dy = at.y - drag.from.y;
        if (!drag.started) {
            if (Math.hypot(dx, dy) * xd.canvas.zoom() < SMALL) return;
            drag.started = true;
            host.setPointerCapture(drag.pointer);
        }

        if (drag.what === "move") {
            drag.dx = dx;
            drag.dy = dy;
            drag.ids = tops();
            xd.state.dragging = true;
            moveBy(drag.ids, dx, dy);
            return;
        }
        drag.area = { x: Math.min(at.x, drag.from.x), y: Math.min(at.y, drag.from.y), width: Math.abs(dx), height: Math.abs(dy) };
        if (!drag.node) {
            drag.node = xd.canvas.s("rect", { class: "band" });
            xd.canvas.svg().append(drag.node);
            xd.state.dragging = true;
        }
        for (const [name, value] of Object.entries(drag.area)) drag.node.setAttribute(name, value);
    }

    function release(event, done) {
        const ended = drag;

        drag = null;
        xd.state.dragging = false;
        if (!ended) return;

        if (ended.what === "tap") {
            if (done) xd.select(ended.id);
            return;
        }
        if (ended.what === "band") {
            if (!ended.node) return;
            ended.node.remove();

            const { x: left, y: top, width, height } = ended.area;
            const caught = view().boxes.filter(box => box.area.x < left + width && box.area.x + box.area.width > left
                && box.area.y < top + height && box.area.y + box.area.height > top).map(box => box.id);

            if (done) xd.selectAll(ended.adding ? [...new Set([...xd.state.chosen, ...caught])] : caught);
            return;
        }
        if (ended.what !== "move") return;
        /* A click on one of several selected keeps that one alone */
        if (!ended.started) {
            if (done && xd.state.chosen.size > 1) xd.select(ended.id);
            return;
        }
        if (done) move(ended.ids, ended.dx, ended.dy);
        else xd.canvas.draw(view());
    }

    /* A name typed where it goes: a new element at a point, or the new name of one */
    function naming(event, { module, id }) {
        const room = host.getBoundingClientRect();
        const types = xd.state.data.types.nodes;
        const at = xd.canvas.svg() ? pointOf(event) : null;
        const prefix = id ? (id.includes(MODULE) ? id.slice(0, id.lastIndexOf(MODULE) + 1) : "") : module ? module + MODULE : "";
        const name = x.h("input", { class: "input", type: "text", value: id ? id.slice(prefix.length) : "", placeholder: "Name, then Enter",
            "aria-label": id ? "New name" : "Name of the new element", autocomplete: "off", spellcheck: "false" });
        const kind = id ? null : x.h("select", { class: "select", "aria-label": "Kind" },
            ...types.map(type => x.h("option", { value: type.name, text: type.title })));
        const problem = x.h("p", { class: "problem", role: "alert", hidden: true });
        const box = x.h("div", { class: "naming" }, name, kind, problem);
        let busy = false;

        if (xd.state.naming) return;
        xd.state.naming = true;
        const last = x.store.get(KIND);
        if (kind && types.some(type => type.name === last)) kind.value = last;

        host.append(box);
        const fits = (value, size) => Math.max(0, Math.min(value, size));
        box.style.left = `${fits(event.clientX - room.left - 20, host.clientWidth - box.offsetWidth) + host.scrollLeft}px`;
        box.style.top = `${fits(event.clientY - room.top - 16, host.clientHeight - box.offsetHeight) + host.scrollTop}px`;

        const close = () => {
            xd.state.naming = false;
            box.remove();
            xd.sync();
        };
        const submit = async () => {
            const typed = name.value.trim();
            const full = prefix + typed;

            if (busy) return;
            if (!typed || full === id) {
                close();
                return;
            }
            busy = true;
            problem.hidden = true;
            try {
                if (id) await xd.call({ action: "edit", ops: { op: "rename", id, to: full } });
                else {
                    const action = { action: "edit", ops: { op: "add", id: full, kind: kind.value, summary: "" } };

                    if (at) action.at = { id: full, x: Math.round(at.x), y: Math.round(at.y) };
                    x.store.set(KIND, kind.value);
                    await xd.call(action);
                }
                close();
                await xd.sync();
                xd.select(full);
            } catch (error) {
                /* What was typed stays */
                problem.textContent = error.message;
                problem.hidden = false;
                name.focus();
            } finally {
                busy = false;
            }
        };
        box.addEventListener("keydown", key => {
            key.stopPropagation();
            if (key.isComposing) return;
            if (key.key === "Escape") close();
            else if (key.key === "Enter") submit();
        });
        box.addEventListener("focusout", out => {
            if (!box.contains(out.relatedTarget) && !name.value.trim() && !busy && box.isConnected) close();
        });
        name.focus();
        name.select();
    }

    function double(event) {
        if (event.target.closest(".naming, button")) return;

        const hit = document.elementFromPoint(event.clientX, event.clientY);
        const node = hit && hit.closest("[data-id]");

        if (node && !xd.state.data.map && hit.classList.contains("title")) naming(event, { id: node.dataset.id });
        else if (node) xd.run("summary");
        else if (!xd.state.data.map) naming(event, { module: xd.canvas.svg() ? moduleAt(pointOf(event)) : "" });
    }

    /* The keys of the drawing, true when one was used */
    function key(event) {
        const onDrawing = event.target === document.body || host.contains(event.target);

        if (event.ctrlKey || event.metaKey) {
            if (event.key === "=" || event.key === "+") xd.canvas.zoomBy(xd.canvas.step);
            else if (event.key === "-") xd.canvas.zoomBy(1 / xd.canvas.step);
            else if (event.key === "0") xd.canvas.zoomTo(1);
            else if (event.key.toLowerCase() === "a" && onDrawing) xd.selectAll(view().boxes.map(box => box.id));
            else return false;
            return true;
        }
        if (event.key === "Escape" && xd.state.chosen.size) {
            xd.select("");
            return true;
        }
        if (!(event.key in ARROWS) || event.altKey || !onDrawing || !xd.state.chosen.size || !xd.canvas.svg()) return false;

        const step = event.shiftKey ? NUDGE.far : NUDGE.one;
        const [across, down] = ARROWS[event.key];

        move(tops(), across * step, down * step);
        return true;
    }

    const spread = touches => Math.hypot(touches[0].clientX - touches[1].clientX, touches[0].clientY - touches[1].clientY);

    host.addEventListener("pointerdown", press);
    host.addEventListener("pointermove", follow);
    host.addEventListener("pointerup", event => release(event, true));
    host.addEventListener("pointercancel", event => release(event, false));
    host.addEventListener("dblclick", double);
    /* The page must not pan while a finger drags an element, two fingers zoom */
    host.addEventListener("touchstart", event => {
        if (event.touches.length === 2) {
            release(event, false);
            pinch = { apart: spread(event.touches) };
            event.preventDefault();
        } else if (drag && drag.what === "move") event.preventDefault();
    }, { passive: false });
    host.addEventListener("touchmove", event => {
        if (!pinch || event.touches.length !== 2) return;
        event.preventDefault();

        const apart = spread(event.touches);
        const middle = { x: (event.touches[0].clientX + event.touches[1].clientX) / 2, y: (event.touches[0].clientY + event.touches[1].clientY) / 2 };

        if (pinch.apart) xd.canvas.zoomBy(apart / pinch.apart, middle);
        pinch.apart = apart;
    }, { passive: false });
    host.addEventListener("touchend", event => {
        if (event.touches.length < 2) pinch = null;
    });
    host.addEventListener("wheel", event => {
        if (!event.ctrlKey || !xd.canvas.svg()) return;
        event.preventDefault();
        xd.canvas.zoomBy(event.deltaY < 0 ? 1.15 : 1 / 1.15, { x: event.clientX, y: event.clientY });
    }, { passive: false });

    xd.canvas.key = key;
})(window.x, window.xd);
