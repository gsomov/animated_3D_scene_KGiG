#version 400

// Цвет объекта, задаётся из программы
uniform vec3 colour;

out vec4 frag_colour;

void main()
{
    frag_colour = vec4(colour, 1.0);
}