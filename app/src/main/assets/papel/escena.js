// Coordinates for the original 1024 x 1536 cutout, from the top left.
function paperScene(ctx, city, pair, w, h, look = 0) {
    const figure = Math.min(h * .865, w * 1.54)
    const scale = figure / pair.height
    const floor = h - Math.max(.075 * h, (h - figure) * .28)
    const x = w / 2 - 536 * scale
    const y = floor - figure
    const backdrop = Math.max(w / city.width, h / city.height) * 1.04
    const bw = city.width * backdrop, bh = city.height * backdrop
    ctx.save()
    ctx.beginPath()
    ctx.rect(0, 0, w, h)
    ctx.clip()
    // Keep the vanishing point behind the cast on ultrawide screens.
    const by = Math.max(h - bh, Math.min(0, h * .62 - bh * .63))
    ctx.drawImage(city, (w - bw) / 2 + look * bw * .018, by, bw, bh)
    const shade = ctx.createLinearGradient(0, h * .62, 0, h)
    shade.addColorStop(0, 'rgba(31,18,50,0)')
    shade.addColorStop(1, 'rgba(28,16,48,.34)')
    ctx.fillStyle = shade
    ctx.fillRect(0, 0, w, h)
    ctx.translate(x, y)
    ctx.scale(scale, scale)
    // A faint, broken reflection on the paving, then contact shadows at the soles.
    ctx.save()
    ctx.translate(0, 3040)
    ctx.scale(1, -1)
    for (let row = 0; row < 226; row += 5) {
        const v = 1536 - row - 5
        ctx.globalAlpha = .28 * (1 - row / 226)
        ctx.drawImage(pair, 0, v, 1024, 5, Math.sin(row * .4) * (1 + row / 21), v, 1024, 5)
    }
    ctx.restore()
    function contact(cx, cy, rx, ry) {
        ctx.save()
        ctx.translate(cx, cy)
        ctx.scale(rx, ry)
        const ink = ctx.createRadialGradient(0, 0, 0, 0, 0, 1)
        ink.addColorStop(0, 'rgba(22,11,30,.91)')
        ink.addColorStop(.55, 'rgba(27,12,31,.67)')
        ink.addColorStop(1, 'rgba(26,11,35,0)')
        ctx.fillStyle = ink
        ctx.fillRect(-1,-1,2,2)
        ctx.restore()
    }
    contact(504, 1509, 570, 61)
    contact(209, 1522, 115, 23)
    contact(351, 1500, 150, 23)
    contact(558, 1505, 113, 20)
    contact(826, 1520, 116, 19)
    ctx.drawImage(pair, 0, 0)
    ctx.restore()
}
