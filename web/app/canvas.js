/* xdraft web: the drawing of the view in SVG and its zoom */
"use strict";

(function (x, xd) {
    const NS = "http://www.w3.org/2000/svg";
    const MARGIN = 40;
    const READABLE = 0.5; /* the first look never shrinks more */
    const HEAD = 11; /* length of the head of an edge */
    const ZOOM = { min: 0.2, max: 3, step: 1.2 };
    /* What a reader calls one character: a cut never splits an accent from its letter nor an emoji */
    const letters = window.Intl && Intl.Segmenter
        ? text => Array.from(new Intl.Segmenter().segment(text), part => part.segment)
        : text => Array.from(text);
    let svg = null;
    let zoom = 1;
    let shown = ""; /* the label of the zoom */
    let looked = null; /* the view, design or map, that was looked at first */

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
            const all = letters(node.textContent);
            let keep = all.length;

            while (keep > 0 && node.getComputedTextLength() > room) {
                keep = Math.max(0, Math.min(keep - 1, Math.floor(keep * room / node.getComputedTextLength())));
                node.textContent = `${all.slice(0, keep).join("")}\u2026`;
            }
        }
    }

    const classes = (kind, item) => `${kind}${item.severity ? ` sev-${item.severity}` : ""}`;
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

    function resize() {
        const bounds = xd.state.data.view.bounds;
        const width = bounds.width + MARGIN * 2;
        const height = bounds.height + MARGIN * 2;

        svg.setAttribute("viewBox", `${bounds.x - MARGIN} ${bounds.y - MARGIN} ${width} ${height}`);
        svg.setAttribute("width", width * zoom);
        svg.setAttribute("height", height * zoom);
    }

    /* The first look at a drawing: all of it, never under half size */
    function firstZoom(host) {
        const bounds = xd.state.data.view.bounds;
        const across = host.clientWidth / (bounds.width + MARGIN * 2);
        const down = host.clientHeight / (bounds.height + MARGIN * 2);

        return Math.max(READABLE, Math.min(1, across, down));
    }

    /* The controls of the zoom, hidden with nothing to zoom on */
    function controls() {
        const host = x.$("#zoom");
        const text = svg ? `${Math.round(zoom * 100)}%` : "";

        if (text === shown) return;
        shown = text;
        if (!text) {
            host.replaceChildren();
            return;
        }
        host.replaceChildren(
            x.button("\u2212", { label: "Zoom out", title: "Zoom out (Ctrl+-)", onclick: () => zoomTo(zoom / ZOOM.step) }),
            x.button(text, { label: "Zoom to 100%", title: "Zoom to 100% (Ctrl+0)", onclick: () => zoomTo(1) }),
            x.button("+", { label: "Zoom in", title: "Zoom in (Ctrl+=)", onclick: () => zoomTo(zoom * ZOOM.step) }),
            x.button("Fit", { title: "See the whole drawing", onclick: fit }));
    }

    /* The point of the drawing under `at` (client coordinates, the middle without) stays there */
    function zoomTo(next, at) {
        if (!svg) return;

        const host = x.$("#canvas");
        const room = host.getBoundingClientRect();
        const offset = at ? { x: at.x - room.left, y: at.y - room.top } : { x: host.clientWidth / 2, y: host.clientHeight / 2 };
        const kept = Math.min(ZOOM.max, Math.max(ZOOM.min, next));
        const ratio = kept / zoom;
        const scroll = { x: (host.scrollLeft + offset.x) * ratio - offset.x, y: (host.scrollTop + offset.y) * ratio - offset.y };

        zoom = kept;
        resize();
        host.scrollLeft = scroll.x;
        host.scrollTop = scroll.y;
        controls();
    }

    function fit() {
        if (!svg) return;

        const host = x.$("#canvas");
        const bounds = xd.state.data.view.bounds;

        zoomTo(Math.min(1, host.clientWidth / (bounds.width + MARGIN * 2), host.clientHeight / (bounds.height + MARGIN * 2)));
        host.scrollLeft = 0;
        host.scrollTop = 0;
    }

    /* A name being typed on the drawing stays, with its cursor */
    function put(host, node) {
        for (const child of [...host.children])
            if (!child.classList.contains("naming")) child.remove();
        host.prepend(node);
    }

    /* Nothing drawn: what to do first */
    function empty() {
        const map = xd.state.data.map;
        const first = map
            ? x.button("Scan the code", { kind: "primary", onclick: () => xd.run("scan") })
            : x.button("Add the first element", { kind: "primary", onclick: () => xd.create("") });
        const hint = map ? "The map shows what the code says" : "Or double-click anywhere and type its name";

        return x.h("div", { class: "empty start" },
            x.h("p", { text: map ? "No code scanned yet" : "Nothing drawn yet" }),
            first,
            x.h("p", { class: "muted", text: hint }));
    }

    function draw(view) {
        const host = x.$("#canvas");
        let scroll = [host.scrollLeft, host.scrollTop];
        const edges = view.edges.map(() => s("g", {}));

        if (!view.frames.length && !view.boxes.length) {
            svg = null;
            put(host, empty());
            controls();
            return;
        }
        svg = s("svg", { role: "img", "aria-label": "Diagram of the project" },
            ...view.frames.map(frame), ...edges, ...view.boxes.map(box));
        if (looked !== xd.state.data.map && host.clientWidth) {
            looked = xd.state.data.map;
            zoom = firstZoom(host);
            scroll = [0, 0];
        }
        resize();
        put(host, svg);
        view.edges.forEach((edge, index) => {
            edges[index].setAttribute("class", classOf(edge));
            drawEdge(edges[index], edge, edge.start, edge.end);
        });
        elide(svg);
        [host.scrollLeft, host.scrollTop] = scroll;
        controls();
        mark();
    }

    /* The selection and the search, without drawing again */
    function mark() {
        if (!svg) return;
        for (const node of svg.querySelectorAll("[data-id]")) {
            node.classList.toggle("selected", xd.state.chosen.has(node.dataset.id));
            node.classList.toggle("faded", Boolean(xd.state.found) && node.classList.contains("box") && !xd.state.found.has(node.dataset.id));
        }
    }

    xd.canvas = {
        draw, mark, fit, zoomTo, s, border, centerOf, drawEdge,
        svg: () => svg,
        zoom: () => zoom,
        zoomBy: (factor, at) => zoomTo(zoom * factor, at),
        step: ZOOM.step,
    };
})(window.x, window.xd);
