uniform sampler2D texture;
uniform float time;

void main() {
    vec2 uv = gl_TexCoord[0].xy;
    vec4 texColor = texture2D(texture, uv);
    vec4 shine = vec4(1, 0.8, 0.4, texColor.a);
    float factor = max(0., 10. * cos(time*2.) - 9.);
    gl_FragColor = mix(texColor, shine, factor);
}