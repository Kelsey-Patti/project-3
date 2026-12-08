uniform sampler2D texture;
uniform vec2 resolution;
uniform float time;
uniform vec2 scale;

int numDrops = 30;
float dropSpeedMin = 0.1;
float dropSpeedMax = 0.5;
vec2 dropSize = vec2(0.004, 0.025);

float random(float x) { return fract(sin(x)*55230.5); }

float dropX(int index) {
    float xSpacing = 1. / float(numDrops);
    float x = xSpacing / 2. + float(index) * xSpacing;
    return x;
}

float dropSpeed(int index) {
    return dropSpeedMin + random(dropX(index)) * (dropSpeedMax - dropSpeedMin);
}

vec2 dropStart(int index) {
    float x = dropX(index);
    float y = random(x);
    return vec2(x, y);
}

vec2 dropPos(int index) {
    vec2 pos = dropStart(index) + time * vec2(0, -dropSpeed(index));
    return vec2(pos.x, mod(pos.y, 1.));
}

bool inDrop(vec2 uv, vec2 drop) {
    return abs(drop.x - uv.x) < dropSize.x && abs(drop.y - uv.y) < dropSize.y;
}

void main()
{
    // coordinates from 0 to 1
    vec2 fragxy = gl_FragCoord.xy/resolution.xy;
    vec2 uv = gl_TexCoord[0].xy;

    vec4 extra = vec4(0, 0, 0, 0);
    
    for (int i = 0; i < numDrops; i++) {
        vec2 drop = dropPos(i);
        if (inDrop(fragxy, drop)) {
            // ------- This section tries to reflect the texture coordinates over the center of the drop ---------
            vec2 worldDiff = drop - fragxy;
            vec2 uvDiff = worldDiff * scale;
            if (length(texture2D(texture, uv + uvDiff)) > 0.01) {
                uv += uvDiff;
            }
            // ---------------------------------------------------------------------------------------------------
            extra += vec4(0, 0, 0, 0);  // add a tint to the drops
        }
    }

    gl_FragColor = texture2D(texture, uv) + extra;
}