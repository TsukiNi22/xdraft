// Page of a client not paired yet: the code `xdraft web --lan` shows goes in the body of a POST, never in a URL
(function (x) {
    "use strict";

    // Shown while the answer is held: the PC asks its yes for a new device
    const waiting = x.h("p", { class: "muted", role: "status", hidden: true, text: "Confirm on the PC: a new device needs a yes there." });

    async function pair(code) {
        // Not at once: a refused or accepted device is answered before it can be read
        const later = setTimeout(() => { waiting.hidden = false; }, 500);

        try {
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
        } finally {
            clearTimeout(later);
            waiting.hidden = true;
        }
    }

    x.i18n.set("en");
    const form = x.pairEntry(pair);

    // The Android application gives the code of a link to the loaded page, never in a URL: sent as if typed
    function paired(code) {
        form.querySelector("input").value = code;
        form.requestSubmit();
    }

    x.$("#pair").replaceChildren(form, waiting);
    if (window.xPairingCode) paired(window.xPairingCode);
    else window.addEventListener("x-pairing-code", (event) => paired(event.detail), { once: true });
})(window.x);
