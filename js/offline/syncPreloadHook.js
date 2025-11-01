/* syncPreloadHook.js
 * Helper to load pre-walked files into SmartSyncManager queue with dedup/compression flags
 */
(function(global){
  function loadIntoQueue(manager, files = []){
    if(!manager || !manager.queue) return 0;
    const seen = new Set();
    for(const f of files){
      if(seen.has(f)) continue;
      seen.add(f);
      manager.queue.add({ type: 'file', data: { path: f, compressed: false }, timestamp: Date.now(), priority: 'low' });
    }
    try{ global.window.walkerHUD?.setQueue(manager.queue.size()); }catch(e){}
    return seen.size;
  }

  module.exports = { loadIntoQueue };
})(typeof global !== 'undefined' ? global : window);


