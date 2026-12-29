// Capitalizes the first letter, for the title of an admonition.
function titlecase(text) {
  if (!text) return '';
  const s = String(text);
  return s.charAt(0).toUpperCase() + s.slice(1);
}
