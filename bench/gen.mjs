export function generate(units) {
  const out = [];
  for (let i = 0; i < units; i++) {
    out.push(
`let g${i}: number = ${i};
const label${i}: string = "unit${i}";
function f${i}(a: number, b: number): number {
    let t: number = a + b * ${i + 1};
    if (t > 10) {
        return t - 1;
    } else {
        return t + 1;
    }
}
let r${i} = f${i}(g${i}, 2);
let x${i} = 0;
while (x${i} < 100) {
    x${i} = x${i} + 10;
}
`);
  }
  return out.join("\n");
}
