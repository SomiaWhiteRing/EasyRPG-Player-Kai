/* Optional WebAssembly SIMD kernel. No imports other than the engine's
 * memory, no stack storage, and no dependency on SIMD in the main module.
 * The caller supplies disjoint, fully allocated ranges of 4*n integers.
 */
#include <wasm_simd128.h>
#include <stdint.h>

static inline v128_t saturated(v128_t a, v128_t b, int subtract) {
    const v128_t result = subtract ? wasm_i32x4_sub(a, b) : wasm_i32x4_add(a, b);
    // Overflow iff (result ^ a) and (subtract ? a ^ b : result ^ b)
    // share the sign bit. The sign of a selects the saturation endpoint.
    const v128_t overflow = wasm_v128_and(wasm_v128_xor(result, a),
        wasm_v128_xor(subtract ? a : result, b));
    const v128_t limit = wasm_v128_xor(wasm_i32x4_shr(a, 31), wasm_i32x4_splat(INT32_MAX));
    return wasm_v128_bitselect(limit, result, wasm_i32x4_shr(overflow, 31));
}

void apply(int32_t *dst, const int32_t *src, int n, int op, const int32_t *mask) {
    for (int i = 0; i < n; i += 4) {
        const v128_t a = wasm_v128_load(dst + i);
        const v128_t b = wasm_v128_load(src + i);
        v128_t value;
        switch (op) {
            case 6: case 7: value = saturated(a, b, op == 7); break;
            case 11: value = wasm_v128_or(a, b); break;
            case 12: value = wasm_v128_and(a, b); break;
            case 13: value = wasm_v128_xor(a, b); break;
            default: return;
        }
        if (mask) value = wasm_v128_and(value, wasm_v128_load(mask + i));
        wasm_v128_store(dst + i, value);
    }
}
