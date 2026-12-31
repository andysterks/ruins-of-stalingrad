const comparison = document.querySelector('.compare');
const divider = comparison.querySelector('input');
function split() {
    const percent = divider.valueAsNumber;
    comparison.style.setProperty('--split', percent + '%');
    comparison.querySelector('.before').hidden = percent < 26;
    comparison.querySelector('.after').hidden = percent > 74;
    divider.setAttribute('aria-valuetext', percent + '% before, ' + (100 - percent) + '% after');
}
divider.addEventListener('input', split);
window.addEventListener('pageshow', split);
split();

const support = document.getElementById('support');
function expandOrders() {
    if (location.hash === '#support') support.open = true;
}
document.querySelector('a[href="#support"]').addEventListener('click', () => { support.open = true; });
window.addEventListener('hashchange', expandOrders);
expandOrders();

// Keep the native MP4 link as a fallback. No media loads on the download
// page until the visitor actually elects to play the film.
const watch = document.getElementById('watch');
const panel = document.querySelector('.screen');
const film = panel.querySelector('video');
if (panel.showModal && film.canPlayType('video/mp4; codecs="avc1.640028, mp4a.40.2"')) {
    watch.setAttribute('aria-haspopup', 'dialog');
    watch.addEventListener('click', event => {
        if (event.ctrlKey || event.metaKey || event.shiftKey || event.altKey) return;
        event.preventDefault();
        if (!film.src) film.src = watch.href;
        panel.showModal();
        film.play().catch(() => { /* Native controls remain available. */ });
    });
    panel.addEventListener('click', event => {
        if (event.target !== panel) return;
        const rect = panel.getBoundingClientRect();
        if (event.clientX < rect.left || event.clientX > rect.right ||
            event.clientY < rect.top || event.clientY > rect.bottom) panel.close();
    });
    panel.addEventListener('close', () => {
        film.pause();
        film.currentTime = 0;
    });
}
