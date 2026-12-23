/* xdraft web: the state shared by the scripts and the calls to the editor */
"use strict";
window.xd = window.xd || {};

(function (x, xd) {
    xd.state = {
        setup: null,
        data: null,
        revision: 0,
        selected: "",
        tab: "details",
        proposal: "",
        gaps: new Set(), /* chosen ones */
        wanted: "",
        found: null, /* ids kept by the search, null: every one */
        dragging: false,
    };

    xd.request = async function (path, options) {
        const response = await fetch(path, Object.assign({ cache: "no-store" }, options));
        const body = await response.json().catch(() => null);

        if (!response.ok) throw new Error((body && body.error) || `${response.status} ${response.statusText}`);
        return body;
    };

    xd.call = action => xd.request("/api/action", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify(action),
    });

    xd.fail = error => x.toast(error.message, "danger", 6000);

    /* The same failure is said once, not at every poll */
    let said = "";

    async function pull() {
        try {
            const data = await xd.request(`/api/state?since=${xd.state.revision}`);

            said = "";
            if (!data.tree || xd.state.dragging) return;
            xd.state.data = data;
            xd.state.revision = data.revision;
            await xd.show();
        } catch (error) {
            const message = error instanceof TypeError ? "The editor stopped: start `xdraft web` again" : error.message;

            if (message !== said) x.toast(message, "danger", 8000);
            said = message;
        }
    }

    /* One pull at a time, a later call asks after the running one */
    let chain = Promise.resolve();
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
