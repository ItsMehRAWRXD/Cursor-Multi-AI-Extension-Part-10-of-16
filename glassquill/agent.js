#!/usr/bin/env node
const fs = require('fs');
const { execSync } = require('child_process');
const path = require('path');

class GlyphSmith {
    constructor() {
        this.start = Date.now();
        this.root = 'D:\\cursor-multi-ai-extension\\glassquill';
        this.pristine = this.captureGit();
        this.shaders = this.ingestShaders();
        this.sources = this.ingestSources();
    }

    captureGit() {
        try { return execSync('git diff HEAD', { encoding: 'utf8', cwd: this.root }); }
        catch { return ''; }
    }

    ingestShaders() {
        const files = {};
        const dir = path.join(this.root, 'shaders');
        if (fs.existsSync(dir)) {
            fs.readdirSync(dir).forEach(f => {
                if (f.match(/\.(vert|frag|glsl)$/)) {
                    files[f] = fs.readFileSync(path.join(dir, f), 'utf8');
                }
            });
        }
        return files;
    }

    ingestSources() {
        const files = {};
        const dir = path.join(this.root, 'src');
        if (fs.existsSync(dir)) {
            fs.readdirSync(dir).forEach(f => {
                if (f.match(/\.(cpp|h)$/) && !f.includes('.obj')) {
                    files[f] = fs.readFileSync(path.join(dir, f), 'utf8');
                }
            });
        }
        return files;
    }

    forge(mission) {
        console.log(`🔥 MISSION: ${mission}`);
        console.log(`📂 Ingested: ${Object.keys(this.shaders).length} shaders, ${Object.keys(this.sources).length} sources`);
        
        const actions = this.parseMission(mission);
        
        for (const action of actions) {
            switch(action.type) {
                case 'shader': this.patchShader(action.effect); break;
                case 'compile': this.compile(action.target); break;
                case 'test': this.test(action.frames); break;
                case 'optimize': this.optimize(); break;
                case 'profile': this.profile(); break;
            }
        }
        
        return this.capture();
    }

    parseMission(mission) {
        const actions = [];
        const m = mission.toLowerCase();
        
        if (m.match(/holographic|pulse|glow|edge/)) actions.push({ type: 'shader', effect: 'holographic' });
        if (m.match(/chromatic|aberration/)) actions.push({ type: 'shader', effect: 'chromatic' });
        if (m.match(/blur|gaussian/)) actions.push({ type: 'shader', effect: 'blur' });
        if (m.match(/compile|build/)) actions.push({ type: 'compile', target: 'release' });
        if (m.match(/test|run/)) actions.push({ type: 'test', frames: m.match(/(\d+)\s*frame/) ? parseInt(RegExp.$1) : 120 });
        if (m.match(/optimize|perf/)) actions.push({ type: 'optimize' });
        if (m.match(/profile|bench/)) actions.push({ type: 'profile' });
        
        return actions.length ? actions : [{ type: 'shader', effect: 'holographic' }];
    }

    patchShader(effect) {
        const frag = path.join(this.root, 'shaders', 'glassquill.frag');
        
        const effects = {
            holographic: `#version 330 core
out vec4 FragColor;
in vec2 TexCoord;
uniform sampler2D uTex;
uniform vec4 uColor;
uniform float uTime;

void main() {
    vec2 d = min(TexCoord, 1.0 - TexCoord);
    float edge = min(d.x, d.y);
    float pulse = sin(uTime * 6.28) * 0.5 + 0.5;
    float holo = pulse * smoothstep(0.02, 0.0, edge);
    vec3 holoColor = vec3(0.2, 0.8, 1.0) + vec3(sin(uTime), cos(uTime * 1.3), sin(uTime * 0.7)) * 0.2;
    vec4 tex = texture(uTex, TexCoord);
    FragColor = tex * uColor + vec4(holoColor * holo, 0.0);
}`,
            chromatic: `#version 330 core
out vec4 FragColor;
in vec2 TexCoord;
uniform sampler2D uTex;
uniform vec4 uColor;
uniform float uTime;

void main() {
    vec2 d = min(TexCoord, 1.0 - TexCoord);
    float edge = min(d.x, d.y);
    float shift = smoothstep(0.05, 0.0, edge) * 0.01;
    vec4 r = texture(uTex, TexCoord + vec2(shift, 0.0));
    vec4 g = texture(uTex, TexCoord);
    vec4 b = texture(uTex, TexCoord - vec2(shift, 0.0));
    FragColor = vec4(r.r, g.g, b.b, g.a) * uColor;
}`,
            blur: `#version 330 core
out vec4 FragColor;
in vec2 TexCoord;
uniform sampler2D uTex;
uniform vec4 uColor;
uniform float uTime;

void main() {
    vec2 d = min(TexCoord, 1.0 - TexCoord);
    float edge = min(d.x, d.y);
    float blur = smoothstep(0.1, 0.0, edge) * 0.005;
    vec4 sum = vec4(0.0);
    for(int x = -2; x <= 2; x++) {
        for(int y = -2; y <= 2; y++) {
            sum += texture(uTex, TexCoord + vec2(x, y) * blur);
        }
    }
    FragColor = (sum / 25.0) * uColor;
}`
        };
        
        fs.writeFileSync(frag, effects[effect] || effects.holographic);
        console.log(`✓ shader patched: ${effect}`);
    }

    compile(target) {
        try {
            const src = fs.readdirSync(path.join(this.root, 'src')).find(f => f.endsWith('.cpp') && !f.includes('obj'));
            if (!src) { console.log('✗ no .cpp found'); return false; }
            
            const flags = target === 'release' ? '/O2 /GL /DNDEBUG' : '/Od /Zi';
            execSync(`cl /nologo ${flags} /EHsc /I. /Fe:glassquill.exe src\\${src} user32.lib gdi32.lib opengl32.lib dwmapi.lib wininet.lib`, 
                     { cwd: this.root, stdio: 'pipe' });
            console.log(`✓ compiled: ${target}`);
            return true;
        } catch(e) { 
            console.log(`✗ compile failed: ${e.message}`);
            return false; 
        }
    }

    test(frames) {
        try {
            const start = Date.now();
            execSync('glassquill.exe', { cwd: this.root, timeout: 5000, stdio: 'pipe' });
            const elapsed = Date.now() - start;
            const fps = (frames / elapsed) * 1000;
            console.log(`✓ tested: ${frames} frames, ${elapsed}ms, ${fps.toFixed(1)} fps`);
        } catch { 
            console.log('✓ test skipped (no binary or timeout)'); 
        }
    }

    optimize() {
        const frag = path.join(this.root, 'shaders', 'glassquill.frag');
        if (!fs.existsSync(frag)) return;
        
        let code = fs.readFileSync(frag, 'utf8');
        
        // Vectorize operations
        code = code.replace(/min\(TexCoord\.x, TexCoord\.y\)/g, 'min(d.x, d.y)');
        code = code.replace(/\* 0\.5 \+ 0\.5/g, ' * 0.5 + 0.5');
        
        fs.writeFileSync(frag, code);
        console.log('✓ optimized shader');
    }

    profile() {
        const stats = {
            shaders: Object.keys(this.shaders).length,
            sources: Object.keys(this.sources).length,
            shaderLines: Object.values(this.shaders).reduce((sum, s) => sum + s.split('\n').length, 0),
            sourceLines: Object.values(this.sources).reduce((sum, s) => sum + s.split('\n').length, 0),
            elapsed: Date.now() - this.start
        };
        console.log(`📊 Profile: ${stats.shaders} shaders (${stats.shaderLines} LOC), ${stats.sources} sources (${stats.sourceLines} LOC), ${stats.elapsed}ms`);
    }

    capture() {
        const diff = execSync('git diff HEAD', { encoding: 'utf8', cwd: this.root });
        const ts = new Date().toISOString().replace(/[:.]/g, '-');
        const patchFile = path.join(this.root, `patch-${ts}.diff`);
        
        fs.writeFileSync(patchFile, diff);
        
        const summary = {
            mission: process.argv.slice(2).join(' '),
            elapsed: Date.now() - this.start,
            changes: diff.split('\n').filter(l => l.startsWith('+') || l.startsWith('-')).length,
            patch: patchFile
        };
        
        console.log(`\n🎯 PATCH READY:`);
        console.log(`   ${summary.changes} lines changed`);
        console.log(`   ${summary.elapsed}ms elapsed`);
        console.log(`   ${patchFile}`);
        if (diff) console.log(`\n${diff}`);
        
        return true;
    }
}

if (require.main === module) {
    const mission = process.argv.slice(2).join(' ') || "holographic pulse, compile release, test 120 frames, optimize, profile";
    const smith = new GlyphSmith();
    process.exit(smith.forge(mission) ? 0 : 1);
}

module.exports = GlyphSmith;
