/* xdraft web: the state shared by the scripts and the calls to the editor */
"use strict";
window.xd = window.xd || {};

(function (x, xd) {
    const LIMIT = 30000; /* ms without an answer: the request is taken as lost */
    const SLOW = { scan: 600000 };
    const RETRIES = [500, 1500, 3000]; /* a change whose answer was lost is asked again */
    const READS = new Set(["element", "search", "preview", "export"]);
    const PAGE = `${Date.now().toString(36)}${Math.random().toString(36).slice(2, 8)}`;
    const NO_ANSWER = "No answer from the editor: nothing you typed is lost, try again";

    xd.state = {
        setup: null,
        data: null,
        revision: 0,
        selected: "", /* the one the panel shows */
        chosen: new Set(), /* every selected one, `selected` among them */
        tab: "details",
        proposal: "",
        gaps: new Set(), /* chosen ones */
        wanted: "",
        found: null, /* ids kept by the search, null: every one */
        dragging: false,
        naming: false, /* a name is typed on the drawing: it is not redrawn meanwhile */
    };

    const problem = (message, more) => Object.assign(new Error(message), more);

    xd.request = async function (path, options, limit) {
        const stop = new AbortController();
        const timer = setTimeout(() => stop.abort(), limit || LIMIT);
        let response;
        let body;

        try {
            response = await fetch(path, Object.assign({ cache: "no-store", signal: stop.signal }, options));
            body = await response.json().catch(() => null);
        } catch (error) {
            throw problem(NO_ANSWER, { lost: true, cause: error });
        } finally {
            clearTimeout(timer);
        }
        if (response.status === 403) throw problem((body && body.error) || "This session ended", { ended: true });
        if (response.status === 413) throw problem("This text is too long to be sent: nothing was saved");
        if (!response.ok) throw problem((body && body.error) || `${response.status} ${response.statusText}`);
        if (body === null) throw problem(NO_ANSWER, { lost: true }); /* cut on the way */
        return body;
    };

    /* "ok", "lost" (tried again, `wait` s from now) or "ended" (only a new link or code opens it again) */
    xd.link = function (state, wait) {
        const node = x.$("#link");
        const before = node.dataset.state || "ok";

        node.dataset.state = state;
        node.hidden = state === "ok";
        if (state === "ok") {
            if (before !== "ok") x.toast("Connected again", "ok");
            return;
        }
        const text = state === "ended" ? "Session ended" : wait ? `Offline: retry in ${wait} s` : "Offline: retrying";

        node.replaceChildren(x.h("span", { class: `badge ${state === "ended" ? "danger" : "warn"}`, text }),
            x.button(state === "ended" ? "Reload" : "Retry now", { onclick: () => state === "ended" ? location.reload() : xd.wake() }));
        node.title = state === "ended" ? "Open the new link `xdraft web` printed, or reload to pair again" : "The editor does not answer";
    };

    let sent = 0;
    const unsent = new Map(); /* a change never answered, by its text: asked again under the same id */
    const pause = ms => new Promise(resolve => setTimeout(resolve, ms));

    /* A change carries an id: asked twice, it is applied once */
    xd.call = async function (action) {
        const text = JSON.stringify(action);
        const id = READS.has(action.action) ? "" : unsent.get(text) || `${PAGE}-${++sent}`;
        const options = {
            method: "POST",
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify(id ? { ...action, request: id } : action),
        };

        for (let turn = 0; ; ++turn) {
            try {
                const answer = await xd.request("/api/action", options, SLOW[action.action]);

                unsent.delete(text);
                return answer;
            } catch (error) {
                if (error.ended) xd.link("ended");
                if (!error.lost) {
                    unsent.delete(text);
                    throw error;
                }
                if (turn === RETRIES.length) {
                    if (id) unsent.set(text, id);
                    throw error;
                }
                xd.link("lost");
                await pause(RETRIES[turn]);
            }
        }
    };

    xd.fail = error => x.toast(error.message, "danger", 6000);

    /* The same failure is said once, not at every poll */
    let said = "";

    /* false: the editor did not give its state */
    async function pull() {
        try {
            const data = await xd.request(`/api/state?since=${xd.state.revision}`);

            said = "";
            xd.link("ok");
            if (!data.tree || xd.state.dragging) return true;
            xd.state.data = data;
            xd.state.revision = data.revision;
            await xd.show();
            return true;
        } catch (error) {
            if (error.lost || error.ended) {
                xd.link(error.ended ? "ended" : "lost");
                return false;
            }
            if (error.message !== said) x.toast(error.message, "danger", 8000);
            said = error.message;
            return false;
        }
    }

    /* One pull at a time, a later call asks after the running one */
    let chain = Promise.resolve(true);
    xd.sync = () => (chain = chain.then(pull));

    /* One change, then what it gives is shown. null: refused, said already */
    xd.change = async function (action) {
        try {
            const answer = await xd.call(action);

            await xd.sync();
            return answer;
        } catch (error) {
            xd.fail(error);
            return null;
        }
    };
})(window.x, window.xd);
