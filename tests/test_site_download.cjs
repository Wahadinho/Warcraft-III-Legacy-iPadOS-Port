// Exercise download.js release hydration and previous-release fallback for pending macOS assets.
const { test } = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const vm = require('node:vm');
const path = require('node:path');

async function runHydrate({ latest, recent }) {
  let recentCalls = 0;
  const meta = { textContent: '' };
  const row = { querySelector: s => (s === '.os-meta' ? meta : null) };
  const makeLink = (pattern, primary) => ({
    href: 'https://example.invalid/static',
    title: '',
    dataset: { assetPattern: pattern },
    classList: { contains: c => primary && c === 'primary-dl' },
    closest: s => (s === '.os-row' ? row : null),
  });
  const dmg = makeLink('^Open-Work-Work-.*-macos-arm64\\.dmg$', true);
  const zip = makeLink('^open-work-work-.*-macos-arm64\\.zip$', false);
  const appImage = makeLink('^Open-Work-Work-.*-x86_64\\.AppImage$', false);
  const sumsLink = { href: '' };
  const handlers = {};

  const document = {
    addEventListener(name, fn) { handlers[name] = fn; },
    getElementById: id => (id === 'sha256sums-link' ? sumsLink : null),
    querySelector: () => null,
    querySelectorAll: s => (s === 'a[data-asset-pattern]' ? [appImage, dmg, zip] : []),
    createElement: () => ({}),
  };
  const window = {
    addEventListener() {},
    OWW: {
      detectPlatform: () => 'macos',
      fetchLatestRelease: async () => latest,
      fetchRecentReleases: async () => { recentCalls += 1; return recent; },
    },
  };
  const script = fs.readFileSync(path.join(__dirname, '../web/assets/download.js'), 'utf8');
  vm.runInNewContext(script, { document, window, location: { hash: '' }, console, setTimeout });
  handlers.DOMContentLoaded();
  await new Promise(resolve => setImmediate(resolve));
  await new Promise(resolve => setImmediate(resolve));
  return { appImage, dmg, zip, meta, sumsLink, recentCalls };
}

test('falls back to the last release with macOS assets while the newest release is still building them', async () => {
  const result = await runHydrate({
    latest: {
      tag_name: 'v0.24.2',
      html_url: 'https://github.com/saschb2b/open-work-work/releases/tag/v0.24.2',
      assets: [
        { name: 'Open-Work-Work-0.24.2-x86_64.AppImage', size: 15728640,
          browser_download_url: 'https://dl/0.24.2/appimage' },
        { name: 'SHA256SUMS.txt', size: 512, browser_download_url: 'https://dl/0.24.2/sums' },
      ],
    },
    recent: [
      { tag_name: 'v0.24.2', assets: [] },
      {
        tag_name: 'v0.24.1',
        assets: [
          { name: 'Open-Work-Work-0.24.1-macos-arm64.dmg', size: 20971520, digest: 'sha256:aaa',
            browser_download_url: 'https://dl/0.24.1/dmg' },
          { name: 'open-work-work-0.24.1-macos-arm64.zip', size: 19922944, digest: 'sha256:bbb',
            browser_download_url: 'https://dl/0.24.1/zip' },
        ],
      },
    ],
  });

  assert.equal(result.recentCalls, 1);
  assert.equal(result.appImage.href, 'https://dl/0.24.2/appimage');
  assert.equal(result.dmg.href, 'https://dl/0.24.1/dmg');
  assert.equal(result.dmg.title, 'sha256:aaa');
  assert.equal(result.zip.href, 'https://dl/0.24.1/zip');
  assert.match(result.meta.textContent, /v0\.24\.2 is still building for this system · offering v0\.24\.1/);
  assert.equal(result.sumsLink.href, 'https://dl/0.24.2/sums');
});

test('does not fetch recent releases once the newest release has its macOS assets', async () => {
  const result = await runHydrate({
    latest: {
      tag_name: 'v0.24.2',
      html_url: 'https://github.com/saschb2b/open-work-work/releases/tag/v0.24.2',
      assets: [
        { name: 'Open-Work-Work-0.24.2-x86_64.AppImage', size: 15728640,
          browser_download_url: 'https://dl/0.24.2/appimage' },
        { name: 'Open-Work-Work-0.24.2-macos-arm64.dmg', size: 20971520,
          browser_download_url: 'https://dl/0.24.2/dmg' },
        { name: 'open-work-work-0.24.2-macos-arm64.zip', size: 19922944,
          browser_download_url: 'https://dl/0.24.2/zip' },
      ],
    },
    recent: [],
  });

  assert.equal(result.recentCalls, 0);
  assert.equal(result.dmg.href, 'https://dl/0.24.2/dmg');
  assert.equal(result.zip.href, 'https://dl/0.24.2/zip');
  assert.equal(result.meta.textContent, 'v0.24.2 · 20.0 MB · Open-Work-Work-0.24.2-macos-arm64.dmg');
});
