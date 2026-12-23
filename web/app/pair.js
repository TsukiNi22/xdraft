// Page of a client not paired yet: the code `xdraft web --lan` shows goes in the body of a POST, never in a URL
(function (x) {
    "use strict";

    async function pair(code) {
        const response = await fetch("/pair", {
            method: "POST",
            cache: "no-store",
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify({ code }),
        });

        if (!response.ok) {
            const answer = await response.json().catch(() => ({}));
            throw new Error(answer.error || `refused (${response.status})`);
        }
        location.replace("/");
    }

    x.i18n.set("en");
    x.$("#pair").replaceChildren(x.pairEntry(pair));
})(window.x);
