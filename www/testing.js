'use strict';

const byId = id => document.getElementById(id);
const textLimit = 16 * 1024;
let previewUrl;
let lastRequest = Promise.resolve();
byId('origin').textContent = window.location.host;

function setStatus(label, state, message) {
    byId('status').textContent = label;
    byId('status').dataset.state = state;
    byId('announcement').textContent = message;
}

function clearResult() {
    byId('exchange').hidden = false;
    byId('response-data').hidden = true;
    byId('headers').textContent = '';
    byId('response-body').textContent = '';
    byId('response-body').hidden = false;
    byId('metrics').textContent = '';
    byId('image-preview').hidden = true;
    byId('image-preview').removeAttribute('src');
    byId('download-file').hidden = true;
    byId('download-file').removeAttribute('href');
    if (previewUrl) {
        URL.revokeObjectURL(previewUrl);
        previewUrl = undefined;
    }
}

async function displayBody(blob, downloadName) {
    const type = blob.type.split(';')[0].toLowerCase();
    const body = byId('response-body');
    const image = ['image/png', 'image/jpeg', 'image/gif', 'image/webp'].includes(type);
    if (image || downloadName) previewUrl = URL.createObjectURL(blob);
    if (downloadName) {
        const link = byId('download-file');
        link.href = previewUrl;
        link.download = downloadName;
        link.hidden = false;
    }
    if (!blob.size) {
        body.textContent = 'Empty body';
    } else if (image) {
        byId('image-preview').src = previewUrl;
        byId('image-preview').hidden = false;
        body.hidden = true;
    } else if (type.startsWith('text/') || ['application/json', 'application/xml'].includes(type)) {
        body.textContent = await blob.slice(0, textLimit).text();
        if (blob.size > textLimit) body.textContent += '\n\n[Showing the first 16 KiB]';
    } else {
        body.textContent = 'Binary response · ' + (type || 'unknown media type');
    }
}

async function send(method, path, body, downloadName) {
    clearResult();
    byId('method').textContent = method;
    byId('path').textContent = path;
    const headers = {};
    let requestDetails = method + ' ' + path;
    if (body instanceof File) {
        headers['Content-Type'] = body.type || 'application/octet-stream';
        requestDetails += '\nContent-Type: ' + headers['Content-Type'] +
            '\n\n' + body.name + ' · ' + body.size.toLocaleString() + ' bytes';
    } else if (typeof body === 'string') {
        headers['Content-Type'] = 'text/plain; charset=utf-8';
        requestDetails += '\nContent-Type: ' + headers['Content-Type'] + '\n\n' + body;
    } else {
        requestDetails += '\n\nEmpty request body';
    }
    byId('request-info').textContent = requestDetails;
    setStatus('Sending', 'pending', 'Waiting for the server…');
    const start = performance.now();
    const controller = new AbortController();
    const timeout = setTimeout(() => controller.abort(), 45000);
    try {
        const response = await fetch(path, { method, headers, body, signal: controller.signal, cache: 'no-store' });
        const blob = await response.blob();
        const elapsed = Math.round(performance.now() - start);
        byId('metrics').textContent = elapsed + ' ms · ' + blob.size.toLocaleString() + ' bytes';
        let message = 'Received HTTP ' + response.status + '.';
        if (response.redirected) {
            const finalUrl = new URL(response.url);
            message += ' The browser followed the redirect to ' + finalUrl.pathname + finalUrl.search + '.';
        }
        setStatus((response.status + ' ' + response.statusText).trim(), response.ok ? 'success' : 'error', message);
        byId('headers').textContent = Array.from(response.headers, ([name, value]) => name + ': ' + value).join('\n') ||
            'No response headers visible.';
        await displayBody(blob, response.ok ? downloadName : undefined);
        byId('response-data').hidden = false;
        return response;
    } catch (error) {
        byId('metrics').textContent = Math.round(performance.now() - start) + ' ms';
        const message = error.name === 'AbortError' ? 'The request timed out after 45 seconds.' :
            'Could not read the response. Check that Webserv is running and this page is open on its port.';
        setStatus('Request failed', 'error', message);
        return null;
    } finally {
        clearTimeout(timeout);
    }
}

// Keep the shared inspector tied to one request at a time, including batch uploads.
window.webservRequest = (method, path, body, downloadName) => {
    const result = lastRequest.then(() => send(method, path, body, downloadName));
    lastRequest = result.catch(() => {});
    return result;
};

const scriptSelect = byId('script');
function updateScript() {
    byId('cgi-body-field').hidden = scriptSelect.selectedOptions[0].dataset.method !== 'POST';
}
scriptSelect.addEventListener('change', updateScript);
updateScript();
byId('cgi-form').addEventListener('submit', async event => {
    event.preventDefault();
    const script = scriptSelect.selectedOptions[0];
    const method = script.dataset.method;
    const button = byId('cgi-form').querySelector('button');
    button.disabled = true;
    try {
        await window.webservRequest(method, script.value, method === 'POST' ? byId('cgi-body').value : undefined);
    } finally {
        button.disabled = false;
    }
});

for (const button of document.querySelectorAll('.route-list button')) {
    button.addEventListener('click', async () => {
        button.disabled = true;
        try {
            await window.webservRequest(button.dataset.method, button.dataset.path);
        } finally {
            button.disabled = false;
        }
    });
}
