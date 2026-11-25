(() => {
    'use strict';

    const byId = id => document.getElementById(id);
    const form = byId('upload-form');
    const files = byId('upload-files');
    const uploadButton = byId('upload-submit');
    const refreshButton = byId('uploads-refresh');
    const deleteButton = byId('uploads-delete');
    const list = byId('uploads-list');
    const summary = byId('uploads-summary');
    const selectAll = byId('uploads-all');
    const selectedCount = byId('uploads-selected');
    const breadcrumbs = byId('uploads-folder');
    const selected = new Set();
    let folder = [];
    let entries = [];
    let busy = false;

    function validName(name) {
        return typeof name === 'string' && name.length > 0 && name !== '.' && name !== '..' &&
            !/[/\\\x00-\x1f\x7f]/.test(name);
    }

    function filePath(name) {
        return '/uploads/' + [...folder, name].map(encodeURIComponent).join('/');
    }

    function button(text, action, label) {
        const node = document.createElement('button');
        node.type = 'button';
        node.textContent = text;
        if (label) node.setAttribute('aria-label', label);
        node.addEventListener('click', action);
        return node;
    }

    function updateControls() {
        const count = entries.filter(entry => entry.kind === 'file').length;
        selectedCount.textContent = selected.size + ' selected';
        selectAll.checked = count > 0 && selected.size === count;
        selectAll.indeterminate = selected.size > 0 && selected.size < count;
        selectAll.disabled = busy || !count;
        uploadButton.disabled = busy || !files.files.length;
        files.disabled = busy;
        refreshButton.disabled = busy;
        deleteButton.disabled = busy || !selected.size;
        for (const control of list.querySelectorAll('button, input')) control.disabled = busy;
        for (const control of breadcrumbs.querySelectorAll('button')) control.disabled = busy;
    }

    function showFolder(parts) {
        if (busy) return;
        folder = parts;
        selected.clear();
        refresh();
    }

    function renderBreadcrumbs() {
        breadcrumbs.replaceChildren();
        const names = ['Uploads', ...folder];
        names.forEach((name, index) => {
            if (index) breadcrumbs.append(' / ');
            if (index < names.length - 1) {
                breadcrumbs.append(button(name, () => showFolder(folder.slice(0, index))));
            } else {
                const current = document.createElement('span');
                current.setAttribute('aria-current', 'location');
                current.textContent = name;
                breadcrumbs.append(current);
            }
        });
    }

    async function fetchFile(name) {
        if (busy) return;
        busy = true;
        updateControls();
        summary.textContent = 'Fetching ' + name + '…';
        try {
            const response = await window.webservRequest('GET', filePath(name), undefined, name);
            summary.textContent = response && response.ok
                ? 'Fetched ' + name + '. The response inspector includes a download link.'
                : 'Could not fetch ' + name + '. See the response inspector.';
        } catch {
            summary.textContent = 'Could not fetch ' + name + '.';
        } finally {
            busy = false;
            updateControls();
        }
    }

    function renderEntries() {
        list.replaceChildren();
        renderBreadcrumbs();
        if (!entries.length) {
            const empty = document.createElement('p');
            empty.textContent = 'This folder is empty.';
            list.append(empty);
        }
        for (const entry of entries) {
            const row = document.createElement('div');
            row.className = 'upload-entry';
            const isFile = entry.kind === 'file';
            const name = document.createElement(isFile ? 'label' : 'span');
            name.className = 'upload-entry-name';
            if (isFile) {
                const checkbox = document.createElement('input');
                checkbox.type = 'checkbox';
                checkbox.checked = selected.has(entry.name);
                checkbox.addEventListener('change', () => {
                    if (checkbox.checked) selected.add(entry.name);
                    else selected.delete(entry.name);
                    updateControls();
                });
                name.append(checkbox);
            }
            name.append(document.createTextNode(entry.name));
            const meta = document.createElement('span');
            meta.className = 'upload-entry-meta';
            meta.textContent = isFile ? entry.size.toLocaleString() + ' B' : 'Folder';
            const action = isFile
                ? button('Fetch', () => fetchFile(entry.name), 'Fetch ' + entry.name)
                : button('Open', () => showFolder([...folder, entry.name]), 'Open folder ' + entry.name);
            row.append(name, meta, action);
            list.append(row);
        }
    }

    async function loadListing(message = '') {
        list.setAttribute('aria-busy', 'true');
        list.replaceChildren();
        entries = [];
        renderBreadcrumbs();
        updateControls();
        summary.textContent = [message, 'Loading files…'].filter(Boolean).join(' ');
        const controller = new AbortController();
        const timeout = setTimeout(() => controller.abort(), 30000);
        try {
            const params = new URLSearchParams({folder: folder.join('/')});
            const response = await fetch('/cgi-bin/upload_list.py?' + params, {
                cache: 'no-store',
                signal: controller.signal
            });
            if (!response.ok) throw new Error('HTTP ' + response.status);
            const data = await response.json();
            if (!Array.isArray(data.entries)) throw new Error('Unexpected listing format');
            entries = data.entries.filter(entry => entry && validName(entry.name) && (
                entry.kind === 'directory' || (entry.kind === 'file' && Number.isSafeInteger(entry.size) && entry.size >= 0)
            ));
            const names = new Set(entries.filter(entry => entry.kind === 'file').map(entry => entry.name));
            for (const name of selected) {
                if (!names.has(name)) selected.delete(name);
            }
            renderEntries();
            const count = entries.length + (entries.length === 1 ? ' item' : ' items') + ' in this folder.';
            summary.textContent = [message, count].filter(Boolean).join(' ');
        } catch (error) {
            entries = [];
            selected.clear();
            list.replaceChildren();
            const cause = error.name === 'AbortError' ? 'Request timed out' : error.message;
            summary.textContent = [message, 'Could not load this folder. ' + cause + '.'].filter(Boolean).join(' ');
        } finally {
            clearTimeout(timeout);
            list.removeAttribute('aria-busy');
        }
    }

    async function refresh() {
        if (busy) return;
        busy = true;
        try {
            await loadListing();
        } finally {
            busy = false;
            updateControls();
        }
    }

    async function changeFiles(method, items) {
        if (busy || !items.length) return;
        busy = true;
        updateControls();
        const uploading = method === 'POST';
        const failures = [];
        let succeeded = 0;
        try {
            for (const item of items) {
                const name = uploading ? item.name : item;
                if (!validName(name)) {
                    failures.push(name + ' (unsupported filename)');
                    continue;
                }
                summary.textContent = (uploading ? 'Uploading ' : 'Deleting ') + name + '…';
                try {
                    const response = await window.webservRequest(method, filePath(name), uploading ? item : undefined);
                    if (response && response.ok) {
                        succeeded++;
                        if (!uploading) selected.delete(name);
                    } else {
                        failures.push(name + (response ? ' (HTTP ' + response.status + ')' : ' (request failed)'));
                    }
                } catch {
                    failures.push(name + ' (request failed)');
                }
            }
            if (uploading && succeeded === items.length) files.value = '';
            let message = (uploading ? 'Uploaded ' : 'Deleted ') + succeeded + ' of ' + items.length + '.';
            if (failures.length) message += ' Failed: ' + failures.join(', ') + '.';
            await loadListing(message);
        } finally {
            busy = false;
            updateControls();
        }
    }

    selectAll.addEventListener('change', () => {
        selected.clear();
        if (selectAll.checked) {
            for (const entry of entries) {
                if (entry.kind === 'file') selected.add(entry.name);
            }
        }
        renderEntries();
        updateControls();
    });
    refreshButton.addEventListener('click', refresh);
    files.addEventListener('change', updateControls);
    form.addEventListener('submit', event => {
        event.preventDefault();
        changeFiles('POST', [...files.files]);
    });
    deleteButton.addEventListener('click', () => {
        if (busy || !selected.size) return;
        const directory = '/uploads/' + (folder.length ? folder.join('/') + '/' : '');
        const names = [...selected];
        const question = 'Delete ' + names.length + (names.length === 1 ? ' file' : ' files') + ' from ' + directory + '?\n\n';
        if (window.confirm(question + names.join('\n'))) changeFiles('DELETE', names);
    });
    refresh();
})();
