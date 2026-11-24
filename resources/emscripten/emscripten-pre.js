Module.arguments = ['--save-path', 'Save', ...(Module.gameArguments || [])];
Module.preRun = [].concat(Module.preRun || [], () => {
  const root = '/easyrpg' + (Module.game.name ? '/' + Module.game.name.toLowerCase() : '');
  FS.mkdirTree(root);
  FS.chdir(root);
  Module.movieSource = self.mountPlayerDirectory(FS, root, Module.game);
  Module.directoryMounted = true;

  // The audio instance has no game loop or persistent state of its own.
  if (Module.audioOnly) return;
  const configPath = '/home/web_user/.config';
  FS.mkdirTree(root + '/Save');
  FS.mkdirTree(configPath);
  if (Module.replayCheckpoint || Module.captureVideoFrame) return;
  FS.mount(IDBFS, {}, root + '/Save');
  FS.mount(IDBFS, {}, configPath);
  addRunDependency('player-storage');
  FS.syncfs(true, error => {
    if (error) Module.printErr(error);
    removeRunDependency('player-storage');
  });
});

Module.syncSaves = () => {
  // Serialize writes so a later snapshot cannot overtake an earlier save.
  Module.savePending = (Module.savePending || Promise.resolve()).catch(() => {}).then(() =>
    new Promise((resolve, reject) => FS.syncfs(false, error => error ? reject(error) : resolve())));
  Module.savePending.catch(error => postMessage({type: 'save-error', message: String(error)}));
  return Module.savePending;
};
