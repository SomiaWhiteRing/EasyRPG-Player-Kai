// Build a local filesystem tree from the same index.json used by the Web Player.
// File contents are read from the game directory on demand by each Worker.
self.mountPlayerDirectory = function mountPlayerDirectory(FS, root, game) {
  const movieSources = new Map();
  const addFile = path => {
    const parts = path.split('/').filter(part => part && part !== '.');
    if (!parts.length || parts.some(part => part === '..')) return;
    const name = parts.pop();
    const dirname = parts.length ? root + '/' + parts.join('/') : root;
    const local = dirname + '/' + name;
    if (movieSources.has(local)) return;
    const source = new URL([...parts, name].map(encodeURIComponent).join('/'), game.url).href;
    FS.mkdirTree(dirname);
    FS.createLazyFile(dirname, name, source, true, false);
    movieSources.set(local, source);
  };

  if (game.index.metadata?.version >= 2) {
    const walk = (node, parent) => {
      const directory = node._dirname ? parent + node._dirname + '/' : parent;
      for (const [key, entry] of Object.entries(node)) {
        if (key === '_dirname') continue;
        if (typeof entry === 'string') addFile(directory + entry);
        else if (entry && typeof entry === 'object') walk(entry, directory);
      }
    };
    if (game.index.cache) walk(game.index.cache, '');
  } else {
    for (const file of Object.values(game.index)) if (typeof file === 'string') addFile(file);
  }

  return path => movieSources.get(FS.lookupPath(path).path);
};
