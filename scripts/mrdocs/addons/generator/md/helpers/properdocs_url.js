// Turns a Mr.Docs page path into the URL ProperDocs serves it at, relative to the page that
// links to it.
//
// ProperDocs serves `a/b.md` from `a/b/`, one level deeper than the file, and `a/index.md`
// from `a/`. Mr.Docs hands templates absolute page paths such as `/cucumber_cpp/library.md`,
// so a link is computed against where the current page is served, not where its file is.
// ProperDocs does not rewrite links inside raw HTML, so they have to be right here.
//
// Adapted from mp-units (https://github.com/mpusz/mp-units), Copyright (c) 2016 Mateusz Pusz,
// MIT license.
function properdocs_url(href, from) {
  if (!href) return '';
  href = String(href);
  // Anything with a scheme is not a page of the reference.
  if (/^[a-z][a-z0-9+.-]*:/i.test(href)) return href;

  const hash = href.indexOf('#');
  const anchor = hash >= 0 ? href.slice(hash) : '';
  const target = hash >= 0 ? href.slice(0, hash) : href;
  if (!/\.md$/i.test(target)) return href;

  const served = function (path) {
    const parts = String(path).replace(/^\/+/, '').split('/');
    const last = parts.pop();
    if (last.toLowerCase() !== 'index.md') {
      parts.push(last.replace(/\.md$/i, ''));
    }
    return parts.filter(function (part) {
      return part.length > 0;
    });
  };

  const to = served(target);
  const here = served(from || '/index.md');

  let common = 0;
  while (common < here.length && common < to.length && here[common] === to[common]) {
    common += 1;
  }
  const parts = [];
  for (let i = common; i < here.length; ++i) parts.push('..');
  for (let i = common; i < to.length; ++i) parts.push(to[i]);

  if (parts.length === 0) return './' + anchor;
  return parts.join('/') + '/' + anchor;
}
