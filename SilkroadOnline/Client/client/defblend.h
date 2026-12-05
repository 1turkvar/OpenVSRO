#pragma once

// defblend<T> (no RTTI of its own; the default blend policy of CEEBlend<T, defblend<T> >, a template
// argument in the RTTI names, e.g. .?AV?$CEEBlend@VVector@@U?$defblend@VVector@@@@@@). The weighted sum
// of two keys: a * fWeightA + b * fWeightB (for the Vector keys the out-of-line 0xC87E20).
template <class T>
struct defblend
{
    static T Blend(const T& a, const T& b, float fWeightA, float fWeightB)
    {
        return a * fWeightA + b * fWeightB;
    }
};
