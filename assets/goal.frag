uniform sampler2D texture;
uniform float time;

void main() {
    vec2 uv = gl_TexCoord[0].xy;
    //uv += sin(vec2(0., time));
    gl_FragColor = texture2D(texture, uv);
}