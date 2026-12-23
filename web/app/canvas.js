/* xdraft web: the drawing of the view in SVG, the drags, the zoom */
"use strict";

(function (x, xd) {
    const NS = "http://www.w3.org/2000/svg";
    const MARGIN = 40;
    const HEAD = 11; /* length of the head of an edge */
    const MODULE = "/"; /* between the parts of an id */
    let svg = null;
    let zoom = 1;

    function s(tag, attrs, ...children) {
        const node = document.createElementNS(NS, tag);

        for (const [name, value] of Object.entries(attrs || {})) {
            if (name === "text") node.textContent = value;
            else node.setAttribute(name, value);
        }
        node.append(...children.filter(child => child));
        return node;
    }

    /* `room`: the width the text is cut to once measured */
    const label = (px, py, text, kind, room, anchor) => s("text", { x: px, y: py, class: kind, "data-room": room, "text-anchor": anchor || "start", text });

    function elide(root) {
        for (const node of root.querySelectorAll("text[data-room]")) {
            const room = Number(node.dataset.room);
            let text = node.textContent;

            while (text.length > 1 && node.getComputedTextLength() > room) {
                const keep = Math.min(text.length - 2, Math.floor(text.length * room / node.getComputedTextLength()));

                text = `${text.slice(0, Math.max(keep, 0))}\u2026`;
                node.textContent = text;
            }
        }
    }

    const classes = (kind, item) => `${kind}${item.severity ? ` sev-${item.severity}` : ""}${item.id === xd.state.selected ? " selected" : ""}`;
    const severity = (item, right, top) => item.severity ? label(right - 8, top, item.severity, item.severity, undefined, "end") : null;

    function frame(item) {
        const { x: left, y: top, width, height } = item.area;

        return s("g", { class: classes(`frame${item.depth % 2 ? " odd" : ""}`, item), "data-id": item.id },
            s("title", { text: item.summary || item.id }),
            s("rect", { class: "shape", x: left, y: top, width, height, rx: 3 }),
            label(left + 10, top + 19, item.title, "title muted", width - 90),
            severity(item, left + width, top + 19));
    }

    function box(item) {
        const { x: left, y: top, width, height } = item.area;
        const rows = item.rows.map((row, index) => label(left + 12, top + 58 + index * 18, row, "member", width - 20));

        return s("g", { class: classes("box", item), "data-id": item.id },
            s("title", { text: item.summary || item.id }),
            s("rect", { class: "shape", x: left, y: top, width, height, rx: 3 }),
            s("rect", { class: `tone tone-${item.tone}`, x: left + 1, y: top + 1, width: 3, height: height - 2 }),
            label(left + 12, top + 18, item.title, "title", width - 80),
            label(left + 12, top + 34, item.kind, "muted", width - 20),
            rows.length ? s("line", { class: "separator", x1: left + 3, y1: top + 44, x2: left + width, y2: top + 44 }) : null,
            ...rows,
            severity(item, left + width, top + 18));
    }

    /* The head of an edge, drawn from its two ends */
    function head(edge, start, end) {
        const length = Math.hypot(end.x - start.x, end.y - start.y);
        if (edge.head === "none" || length < HEAD) return [];

        const along = { x: (end.x - start.x) / length, y: (end.y - start.y) / length };
        const at = (from, forward, side) => `${from.x + along.x * forward - along.y * side},${from.y + along.y * forward + along.x * side}`;

        if (edge.head === "triangle") {
            return [s("polygon", { class: "hollow", points: [at(end, 0, 0), at(end, -HEAD, HEAD / 2), at(end, -HEAD, -HEAD / 2)].join(" ") })];
        }
        if (edge.head === "diamond") { /* at the source */
            const points = [at(start, 0, 0), at(start, HEAD * 0.75, HEAD * 0.4), at(start, HEAD * 1.5, 0), at(start, HEAD * 0.75, -HEAD * 0.4)];

            return [s("polygon", { class: edge.line === "dashed" ? "hollow" : "", points: points.join(" ") })];
        }
        return [HEAD * 0.45, -HEAD * 0.45].map(side => {
            const [px, py] = at(end, -HEAD, side).split(",");

            return s("line", { x1: end.x, y1: end.y, x2: px, y2: py });
        });
    }

    function edgeParts(edge, start, end) {
        const middle = { x: (start.x + end.x) / 2, y: (start.y + end.y) / 2 };
        const parts = [
            s("title", { text: `${edge.from} ${edge.kind} ${edge.to}` }),
            s("line", { class: "link", x1: start.x, y1: start.y, x2: end.x, y2: end.y }),
            ...head(edge, start, end),
        ];

        if (edge.label) parts.push(label(middle.x, middle.y + 4, edge.label, "muted", 140, "middle"));
        return parts;
    }

    /* The text of an edge gets the background behind it, once measured */
    function back(group) {
        const text = group.querySelector("text");
        if (!text) return;

        const size = text.getBBox();
        group.insertBefore(s("rect", { x: size.x - 3, y: size.y, width: size.width + 6, height: size.height }), text);
    }

    function drawEdge(group, edge, start, end) {
        group.replaceChildren(...edgeParts(edge, start, end));
        elide(group);
        back(group);
    }

    const classOf = edge => `edge${edge.line === "dashed" ? " dashed" : ""}${edge.cycle ? " cycle" : ""}`;

    /* Where the line from the center of `area` towards `to` leaves it */
    function border(area, to) {
        const center = { x: area.x + area.width / 2, y: area.y + area.height / 2 };
        const dx = to.x - center.x;
        const dy = to.y - center.y;
        if (dx === 0 && dy === 0) return center;

        const scale = Math.min(dx === 0 ? Infinity : area.width / 2 / Math.abs(dx), dy === 0 ? Infinity : area.height / 2 / Math.abs(dy));
        return { x: center.x + dx * scale, y: center.y + dy * scale };
    }

    const centerOf = area => ({ x: area.x + area.width / 2, y: area.y + area.height / 2 });

    function resize(bounds) {
        const width = bounds.width + MARGIN * 2;
        const height = bounds.height + MARGIN * 2;

        svg.setAttribute("viewBox", `${bounds.x - MARGIN} ${bounds.y - MARGIN} ${width} ${height}`);
        svg.setAttribute("width", width * zoom);
        svg.setAttribute("height", height * zoom);
    }

    const pointOf = event => new DOMPoint(event.clientX, event.clientY).matrixTransform(svg.getScreenCTM().inverse());
    const under = event => {
        const hit = document.elementFromPoint(event.clientX, event.clientY);

        return hit && hit.closest("[data-id]");
    };

    /* The deepest module at a point, "" for the root */
    function moduleAt(view, point) {
        const inside = view.frames.filter(f => point.x >= f.area.x && point.x <= f.area.x + f.area.width
            && point.y >= f.area.y && point.y <= f.area.y + f.area.height);

        inside.sort((a, b) => b.depth - a.depth);
        return inside.length ? inside[0].id : "";
    }

    /* A module drags what it holds, the edges follow */
    function moveBy(drag, dx, dy) {
        const moved = id => id === drag.id || id.startsWith(drag.id + MODULE);
        const areas = new Map();

        for (const item of [...drag.view.frames, ...drag.view.boxes]) {
            const shift = moved(item.id);

            areas.set(item.id, shift ? { ...item.area, x: item.area.x + dx, y: item.area.y + dy } : item.area);
        }
        for (const node of svg.querySelectorAll("[data-id]")) {
            if (moved(node.dataset.id)) node.setAttribute("transform", `translate(${dx} ${dy})`);
        }
        svg.querySelectorAll(".edge").forEach((group, index) => {
            const edge = drag.view.edges[index];
            const from = areas.get(edge.from);
            const to = areas.get(edge.to);

            if (!from || !to || (!moved(edge.from) && !moved(edge.to))) return;
            drawEdge(group, edge, border(from, centerOf(to)), border(to, centerOf(from)));
        });
    }

    function listen(view) {
        let drag = null;

        svg.addEventListener("pointerdown", event => {
            const item = event.target.closest("[data-id]");
            if (event.button !== 0) return;

            /* With a finger the first touch selects and pans, the next one drags what is selected */
            const chosen = item && (event.pointerType !== "touch" || item.dataset.id === xd.state.selected);

            xd.select(item ? item.dataset.id : "");
            if (chosen) drag = { id: item.dataset.id, view, from: pointOf(event), dx: 0, dy: 0, pointer: event.pointerId };
        });
        /* The page must not pan while the finger drags an element */
        svg.addEventListener("touchstart", event => {
            if (drag && event.touches.length === 1) event.preventDefault();
        }, { passive: false });
        svg.addEventListener("pointermove", event => {
            if (drag && !(event.buttons & 1)) drag = null; /* released outside */
            if (!drag) return;

            const at = pointOf(event);
            drag.dx = at.x - drag.from.x;
            drag.dy = at.y - drag.from.y;
            if (!xd.state.dragging && Math.hypot(drag.dx, drag.dy) < 3) return;
            if (!xd.state.dragging) svg.setPointerCapture(drag.pointer);
            xd.state.dragging = true;
            moveBy(drag, drag.dx, drag.dy);
        });
        const drop = async done => {
            const ended = drag;
            drag = null;
            if (!ended || !xd.state.dragging) return;
            xd.state.dragging = false;

            const answer = done ? await xd.change({ action: "move", id: ended.id, dx: ended.dx, dy: ended.dy }) : null;
            if (!answer) xd.canvas.draw(xd.state.data.view); /* put back */
        };
        svg.addEventListener("pointerup", () => drop(true));
        svg.addEventListener("pointercancel", () => drop(false));
        svg.addEventListener("dblclick", event => {
            const item = under(event);

            if (item) xd.run("summary");
            else xd.create(moduleAt(view, pointOf(event)));
        });
    }

    function draw(view) {
        const host = x.$("#canvas");
        const scroll = [host.scrollLeft, host.scrollTop];
        const edges = view.edges.map(() => s("g", {}));

        if (!view.frames.length && !view.boxes.length) {
            svg = null;
            host.replaceChildren(x.h("p", {
                class: "empty",
                text: "Nothing here yet: double-click to add an element",
                ondblclick: () => xd.create(""),
            }));
            return;
        }
        svg = s("svg", { role: "img", "aria-label": "Diagram of the project" },
            ...view.frames.map(frame), ...edges, ...view.boxes.map(box));
        resize(view.bounds);
        host.replaceChildren(svg);
        view.edges.forEach((edge, index) => {
            edges[index].setAttribute("class", classOf(edge));
            drawEdge(edges[index], edge, edge.start, edge.end);
        });
        elide(svg);
        [host.scrollLeft, host.scrollTop] = scroll;
        listen(view);
        mark();
    }

    /* The selection and the search, without drawing again */
    function mark() {
        if (!svg) return;
        for (const node of svg.querySelectorAll("[data-id]")) {
            node.classList.toggle("selected", node.dataset.id === xd.state.selected);
            node.classList.toggle("faded", Boolean(xd.state.found) && node.classList.contains("box") && !xd.state.found.has(node.dataset.id));
        }
    }

    x.$("#canvas").addEventListener("wheel", event => {
        if (!event.ctrlKey || !svg) return;
        event.preventDefault();

        const host = x.$("#canvas");
        const room = host.getBoundingClientRect();
        const offset = { x: event.clientX - room.left, y: event.clientY - room.top };
        const next = Math.min(3, Math.max(0.2, zoom * (event.deltaY < 0 ? 1.15 : 1 / 1.15)));
        const ratio = next / zoom;
        const scroll = { x: (host.scrollLeft + offset.x) * ratio - offset.x, y: (host.scrollTop + offset.y) * ratio - offset.y };

        zoom = next;
        resize(xd.state.data.view.bounds);
        host.scrollLeft = scroll.x;
        host.scrollTop = scroll.y;
    }, { passive: false });

    xd.canvas = { draw, mark };
})(window.x, window.xd);
