import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root
    color: "#111419"
    border.width: 1
    border.color: theme.border
    clip: true

    property var mapData: backend.galaxyMapData
    property int selectedStopIndex: -1
    property int selectedSystemIdx: -1
    property int hoveredSystemIdx: -1
    property bool showAllRoutes: false
    property bool focusSelectedLeg: true

    // Camera state (world coordinates, Y points north like APEX MU)
    property real camX: 280.0
    property real camY: -120.0
    property real zoom: 1.4
    property bool cameraInitialized: false
    property real dragStartX: 0
    property real dragStartY: 0
    property real dragCamX: 0
    property real dragCamY: 0
    property bool dragging: false
    property real hoverScreenX: 0
    property real hoverScreenY: 0
    property var systemHits: []

    signal stopSelected(int stopIndex)
    signal addStopRequested(string locationId)
    signal mapControlUsed()

    function systemsArr() {
        return (mapData && mapData.systems) ? mapData.systems : []
    }

    function screenX(wx) {
        return width * 0.5 + (wx - camX) * zoom
    }

    function screenY(wy) {
        return height * 0.5 - (wy - camY) * zoom
    }

    function worldX(sx) {
        return camX + (sx - width * 0.5) / Math.max(0.01, zoom)
    }

    function worldY(sy) {
        return camY - (sy - height * 0.5) / Math.max(0.01, zoom)
    }

    function clampZoom(z) {
        return Math.max(0.15, Math.min(14.0, z))
    }

    function fitBounds(minX, maxX, minY, maxY, padPx) {
        const w = Math.max(100, width)
        const h = Math.max(100, height)
        const spanX = Math.max(40, maxX - minX)
        const spanY = Math.max(40, maxY - minY)
        const zx = Math.max(0.15, (w - padPx * 2) / spanX)
        const zy = Math.max(0.15, (h - padPx * 2) / spanY)
        camX = (minX + maxX) * 0.5
        camY = (minY + maxY) * 0.5
        zoom = clampZoom(Math.min(zx, zy))
        canvas.requestPaint()
    }

    function fitGalaxy() {
        const b = mapData ? mapData.bounds : null
        if (!b) return
        fitBounds(Number(b.minX || -500), Number(b.maxX || 500),
                  Number(b.minY || -500), Number(b.maxY || 500), 36)
    }

    function focusHome() {
        const sys = systemsArr()
        const hi = mapData && mapData.homeSystemIdx !== undefined ? Number(mapData.homeSystemIdx) : -1
        if (hi >= 0 && hi < sys.length) {
            camX = Number(sys[hi].x || 0)
            camY = Number(sys[hi].y || 0)
            zoom = 2.0
            canvas.requestPaint()
        } else {
            fitGalaxy()
        }
    }

    function fitRoute() {
        const sys = systemsArr()
        if (sys.length === 0) return
        const ar = mapData ? mapData.activeRoute : null
        const stops = (ar && ar.stops) ? ar.stops : []
        const legs = (ar && ar.legs) ? ar.legs : []
        let minX = 1e9, maxX = -1e9, minY = 1e9, maxY = -1e9
        let found = false
        for (let i = 0; i < stops.length; ++i) {
            const idx = Number(stops[i].systemIdx)
            if (idx >= 0 && idx < sys.length) {
                const s = sys[idx]
                minX = Math.min(minX, Number(s.x))
                maxX = Math.max(maxX, Number(s.x))
                minY = Math.min(minY, Number(s.y))
                maxY = Math.max(maxY, Number(s.y))
                found = true
            }
        }
        for (let i = 0; i < legs.length; ++i) {
            const path = legs[i].pathSystemIndices || []
            for (let j = 0; j < path.length; ++j) {
                const idx = Number(path[j])
                if (idx >= 0 && idx < sys.length) {
                    const s = sys[idx]
                    minX = Math.min(minX, Number(s.x))
                    maxX = Math.max(maxX, Number(s.x))
                    minY = Math.min(minY, Number(s.y))
                    maxY = Math.max(maxY, Number(s.y))
                    found = true
                }
            }
        }
        if (found) {
            fitBounds(minX - 35, maxX + 35, minY - 35, maxY + 35, 64)
        } else {
            focusHome()
        }
    }

    function focusSystem(sysIdx, targetZoom) {
        const sys = systemsArr()
        if (sysIdx < 0 || sysIdx >= sys.length) return
        camX = Number(sys[sysIdx].x || 0)
        camY = Number(sys[sysIdx].y || 0)
        if (targetZoom !== undefined)
            zoom = clampZoom(targetZoom)
        selectedSystemIdx = sysIdx
        canvas.requestPaint()
    }

    function jumpToLocationQuery(q) {
        const raw = String(q || "").trim()
        if (raw.length === 0) return
        const clean = raw.toUpperCase()
        const parenMatch = raw.match(/\(([A-Z]{2}-\d{3}[A-Z]?)\)/i)
        const extractedId = parenMatch ? parenMatch[1].toUpperCase() : ""
        const sys = systemsArr()
        for (let i = 0; i < sys.length; ++i) {
            const s = sys[i]
            const cx = String(s.cxCode || "").toUpperCase()
            const nat = String(s.naturalId || "").toUpperCase()
            const name = String(s.name || "").toUpperCase()
            if (cx === clean || nat === clean || name === clean
                || (extractedId.length > 0 && nat === extractedId)
                || (name + " (" + nat + ")") === clean) {
                focusSystem(i, Math.max(zoom, 4.2))
                return
            }
            const planets = s.planets || []
            for (let p = 0; p < planets.length; ++p) {
                const pl = planets[p]
                const pNat = String(pl.naturalId || "").toUpperCase()
                const pName = String(pl.name || "").toUpperCase()
                if (pNat === clean || pName === clean
                    || (extractedId.length > 0 && pNat === extractedId)
                    || (pName + " (" + pNat + ")") === clean) {
                    focusSystem(i, Math.max(zoom, 5.2))
                    return
                }
            }
        }
        // Fallback substring match on planets then systems
        for (let i = 0; i < sys.length; ++i) {
            const planets = sys[i].planets || []
            for (let p = 0; p < planets.length; ++p) {
                const pName = String(planets[p].name || "").toUpperCase()
                const pNat = String(planets[p].naturalId || "").toUpperCase()
                if (pName.indexOf(clean) >= 0 || pNat.indexOf(clean) >= 0) {
                    focusSystem(i, Math.max(zoom, 5.2))
                    return
                }
            }
        }
        for (let i = 0; i < sys.length; ++i) {
            const name = String(sys[i].name || "").toUpperCase()
            const nat = String(sys[i].naturalId || "").toUpperCase()
            if (name.indexOf(clean) >= 0 || nat.indexOf(clean) >= 0) {
                focusSystem(i, Math.max(zoom, 4.2))
                return
            }
        }
    }

    onMapDataChanged: {
        if (!cameraInitialized && width > 50 && height > 50 && systemsArr().length > 0) {
            cameraInitialized = true
            fitRoute()
        } else {
            canvas.requestPaint()
        }
    }
    onSelectedStopIndexChanged: canvas.requestPaint()
    onSelectedSystemIdxChanged: canvas.requestPaint()
    onShowAllRoutesChanged: canvas.requestPaint()
    onFocusSelectedLegChanged: canvas.requestPaint()
    onWidthChanged: {
        if (!cameraInitialized && width > 50 && height > 50 && systemsArr().length > 0) {
            cameraInitialized = true
            fitRoute()
        } else {
            canvas.requestPaint()
        }
    }
    onHeightChanged: {
        if (!cameraInitialized && width > 50 && height > 50 && systemsArr().length > 0) {
            cameraInitialized = true
            fitRoute()
        } else {
            canvas.requestPaint()
        }
    }

    function findNearestSystem(mx, my, maxDist) {
        const sys = systemsArr()
        let best = -1
        let bestD2 = maxDist * maxDist
        for (let i = 0; i < sys.length; ++i) {
            const sx = screenX(Number(sys[i].x || 0))
            const sy = screenY(Number(sys[i].y || 0))
            const dx = sx - mx
            const dy = sy - my
            const d2 = dx * dx + dy * dy
            if (d2 < bestD2) {
                bestD2 = d2
                best = i
            }
        }
        return best
    }

    function findNearestStopPin(mx, my) {
        const ar = mapData ? mapData.activeRoute : null
        const stops = (ar && ar.stops) ? ar.stops : []
        const sys = systemsArr()
        let seenCount = {}
        for (let i = 0; i < stops.length; ++i) {
            const sIdx = Number(stops[i].systemIdx)
            if (sIdx < 0 || sIdx >= sys.length) continue
            const occ = seenCount[sIdx] || 0
            seenCount[sIdx] = occ + 1
            const sx = screenX(Number(sys[sIdx].x || 0)) + occ * 14
            const sy = screenY(Number(sys[sIdx].y || 0)) - 16 - occ * 2
            const dx = sx - mx
            const dy = sy - my
            if (dx * dx + dy * dy <= 14 * 14)
                return Number(stops[i].stopIndex)
        }
        return -1
    }

    Canvas {
        id: canvas
        anchors.fill: parent
        renderStrategy: Canvas.Cooperative

        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()
            ctx.fillStyle = "#0e1217"
            ctx.fillRect(0, 0, width, height)

            const sys = root.systemsArr()
            const edges = (root.mapData && root.mapData.edges) ? root.mapData.edges : []
            const ar = (root.mapData && root.mapData.activeRoute) ? root.mapData.activeRoute : {}
            const stops = ar.stops || []
            const legs = ar.legs || []
            const otherRoutes = (root.mapData && root.mapData.otherRoutes) ? root.mapData.otherRoutes : []
            const ships = (root.mapData && root.mapData.ships) ? root.mapData.ships : []

            // Subtle coordinate grid
            const gridStep = root.zoom < 0.6 ? 500 : (root.zoom < 2.2 ? 200 : (root.zoom < 5.0 ? 50 : 20))
            const wx0 = Math.floor(root.worldX(0) / gridStep) * gridStep
            const wx1 = root.worldX(width)
            const wy0 = Math.floor(root.worldY(height) / gridStep) * gridStep
            const wy1 = root.worldY(0)
            ctx.strokeStyle = "#171d25"
            ctx.lineWidth = 1
            ctx.beginPath()
            for (let gx = wx0; gx <= wx1; gx += gridStep) {
                const sx = Math.round(root.screenX(gx)) + 0.5
                ctx.moveTo(sx, 0)
                ctx.lineTo(sx, height)
            }
            for (let gy = wy0; gy <= wy1; gy += gridStep) {
                const sy = Math.round(root.screenY(gy)) + 0.5
                ctx.moveTo(0, sy)
                ctx.lineTo(width, sy)
            }
            ctx.stroke()

            if (sys.length === 0) {
                ctx.fillStyle = "#8994a0"
                ctx.font = "12px sans-serif"
                ctx.textAlign = "center"
                ctx.fillText(qsTr("Sync FIO Galaxy Index (press SYNC or 04. FINDER) to load star systems & jump lanes."), width * 0.5, height * 0.5)
                return
            }

            // 1. Background FTL Jump Lanes (softened so active route pops clearly)
            ctx.strokeStyle = root.zoom < 0.8 ? "#202d3b" : "#28394b"
            ctx.lineWidth = Math.max(0.9, Math.min(1.4, root.zoom * 0.45))
            ctx.beginPath()
            for (let i = 0; i + 1 < edges.length; i += 2) {
                const a = sys[edges[i]]
                const b = sys[edges[i + 1]]
                if (!a || !b) continue
                const ax = root.screenX(a.x), ay = root.screenY(a.y)
                const bx = root.screenX(b.x), by = root.screenY(b.y)
                if ((ax < -20 && bx < -20) || (ax > width + 20 && bx > width + 20)
                    || (ay < -20 && by < -20) || (ay > height + 20 && by > height + 20))
                    continue
                ctx.moveTo(ax, ay)
                ctx.lineTo(bx, by)
            }
            ctx.stroke()

            // 2. Other Saved Routes (comparison overlay)
            if (root.showAllRoutes && otherRoutes.length > 0) {
                ctx.save()
                ctx.setLineDash([4, 4])
                ctx.lineWidth = 1.6
                for (let r = 0; r < otherRoutes.length; ++r) {
                    const oLegs = otherRoutes[r].legs || []
                    ctx.strokeStyle = r % 2 === 0 ? "rgba(63, 162, 222, 0.35)" : "rgba(180, 142, 255, 0.35)"
                    ctx.beginPath()
                    for (let l = 0; l < oLegs.length; ++l) {
                        const p = oLegs[l].pathSystemIndices || []
                        for (let j = 0; j + 1 < p.length; ++j) {
                            const a = sys[p[j]], b = sys[p[j + 1]]
                            if (!a || !b) continue
                            ctx.moveTo(root.screenX(a.x), root.screenY(a.y))
                            ctx.lineTo(root.screenX(b.x), root.screenY(b.y))
                        }
                    }
                    ctx.stroke()
                }
                ctx.restore()
            }

            // 3. Active Flight Route Legs (Focus Mode + outlined multi-chevron Bezier arcs!)
            const legPalette = ["#f7a600", "#3fa2de", "#4ade80", "#c084fc", "#fb7185", "#38bdf8"]
            const focusIdx = (root.focusSelectedLeg && root.selectedStopIndex >= 0 && root.selectedStopIndex < legs.length)
                             ? root.selectedStopIndex : -1

            // Build lookup sets: numbered stop systems vs. jump-through transit systems
            let stopSysSet = {}
            for (let s = 0; s < stops.length; ++s) {
                const sIdx = Number(stops[s].systemIdx)
                if (sIdx >= 0) stopSysSet[sIdx] = true
            }
            let transitSysColor = {}

            // Count undirected & directed hop occurrences so parallel/return legs fan out cleanly
            let dirCount = {}
            let undirPresent = {}
            for (let l = 0; l < legs.length; ++l) {
                const path = legs[l].pathSystemIndices || []
                for (let j = 0; j + 1 < path.length; ++j) {
                    const u = path[j], v = path[j + 1]
                    const uk = u < v ? (u + "-" + v) : (v + "-" + u)
                    undirPresent[uk] = (undirPresent[uk] || 0) + 1
                }
            }

            // Helper: draw one curved Bezier leg (called dimmed first, focused leg last on top!)
            function drawOneLeg(l) {
                const leg = legs[l]
                const path = leg.pathSystemIndices || []
                if (path.length < 2) return
                const isBlocked = (leg.tone === "red")
                const isTight = (leg.tone === "yellow")
                const isFocused = (l === focusIdx)
                const isDimmed = (focusIdx >= 0 && !isFocused)
                const col = isBlocked ? "#ef4444" : legPalette[l % legPalette.length]

                ctx.save()
                ctx.globalAlpha = isDimmed ? 0.24 : 1.0
                ctx.lineCap = "round"

                // Record jump-through transit systems for hollow rings
                for (let j = 1; j < path.length - 1; ++j) {
                    const tIdx = path[j]
                    if (!stopSysSet[tIdx] && (!transitSysColor[tIdx] || isFocused))
                        transitSysColor[tIdx] = col
                }

                let pillCandidates = []
                for (let j = 0; j + 1 < path.length; ++j) {
                    const u = path[j], v = path[j + 1]
                    const a = sys[u], b = sys[v]
                    if (!a || !b) continue
                    const ax = root.screenX(a.x), ay = root.screenY(a.y)
                    const bx = root.screenX(b.x), by = root.screenY(b.y)
                    const dx = bx - ax, dy = by - ay
                    const len = Math.max(1, Math.sqrt(dx * dx + dy * dy))
                    const nx = -dy / len, ny = dx / len

                    const dk = u + ">" + v
                    const uk = u < v ? (u + "-" + v) : (v + "-" + u)
                    const rep = dirCount[dk] || 0
                    dirCount[dk] = rep + 1
                    const multi = (undirPresent[uk] || 0) > 1
                    const bowBase = multi ? Math.min(34, Math.max(18, len * 0.24)) : 0
                    const bow = bowBase + rep * 16
                    const cx = (ax + bx) * 0.5 + nx * bow
                    const cy = (ay + by) * 0.5 + ny * bow

                    // Subtle outer glow on focused leg for unmistakable separation
                    if (isFocused) {
                        ctx.save()
                        ctx.globalAlpha = 0.22
                        ctx.strokeStyle = col
                        ctx.lineWidth = 7.0
                        ctx.setLineDash([])
                        ctx.beginPath()
                        ctx.moveTo(ax, ay)
                        ctx.quadraticCurveTo(cx, cy, bx, by)
                        ctx.stroke()
                        ctx.restore()
                    }

                    // Core leg arc
                    ctx.strokeStyle = col
                    ctx.lineWidth = isFocused ? 3.2 : (isDimmed ? 1.5 : (isBlocked ? 2.8 : 2.3))
                    if (isBlocked)
                        ctx.setLineDash([7, 5])
                    else
                        ctx.setLineDash([])
                    ctx.beginPath()
                    ctx.moveTo(ax, ay)
                    ctx.quadraticCurveTo(cx, cy, bx, by)
                    ctx.stroke()
                    ctx.setLineDash([])

                    // True quadratic Bezier chevron(s) along exact curve tangent B'(t)
                    const tSamples = isDimmed ? (len >= 40 ? [0.5] : [])
                                   : (len > 110 ? [0.30, 0.55, 0.80] : (len >= 24 ? [0.52] : []))
                    for (let ti = 0; ti < tSamples.length; ++ti) {
                        const t = tSamples[ti]
                        const mt = 1.0 - t
                        const px = mt * mt * ax + 2 * mt * t * cx + t * t * bx
                        const py = mt * mt * ay + 2 * mt * t * cy + t * t * by
                        const tx = 2 * mt * (cx - ax) + 2 * t * (bx - cx)
                        const ty = 2 * mt * (cy - ay) + 2 * t * (by - cy)
                        const tl = Math.max(0.001, Math.sqrt(tx * tx + ty * ty))
                        const ux = tx / tl, uy = ty / tl
                        const sz = isFocused ? 7.0 : (isDimmed ? 4.5 : 6.0)

                        ctx.beginPath()
                        ctx.moveTo(px + ux * sz * 0.6, py + uy * sz * 0.6)
                        ctx.lineTo(px - ux * sz * 0.7 - uy * sz * 0.72, py - uy * sz * 0.7 + ux * sz * 0.72)
                        ctx.lineTo(px - ux * sz * 0.25, py - uy * sz * 0.25)
                        ctx.lineTo(px - ux * sz * 0.7 + uy * sz * 0.72, py - uy * sz * 0.7 - ux * sz * 0.72)
                        ctx.closePath()
                        if (!isDimmed) {
                            ctx.strokeStyle = "#0e1217"
                            ctx.lineWidth = 2.0
                            ctx.stroke()
                        }
                        ctx.fillStyle = isFocused ? "#ffffff" : col
                        ctx.fill()
                    }

                    const mx = 0.25 * ax + 0.5 * cx + 0.25 * bx
                    const my = 0.25 * ay + 0.5 * cy + 0.25 * by
                    pillCandidates.push({ mx: mx, my: my, nx: nx, ny: ny, len: len, j: j })
                }

                // Leg summary pill (hidden on dimmed legs to eliminate visual clutter!)
                if (!isDimmed && root.zoom >= 0.45 && pillCandidates.length > 0) {
                    let pick = pillCandidates[Math.floor((pillCandidates.length - 1) * 0.5)]
                    for (let c = 0; c < pillCandidates.length; ++c) {
                        if (pillCandidates[c].len > pick.len * 1.15)
                            pick = pillCandidates[c]
                    }
                    const px = pick.mx + pick.nx * 14
                    const py = pick.my + pick.ny * 14
                    const warn = isBlocked ? " ✕" : (isTight ? " ⚠" : "")
                    const txt = "L" + (l + 1) + ": " + (l + 1) + "→" + (l + 2) + " · " + leg.jumps + "j · " + Math.round(leg.ffBurn) + "FF" + warn
                    ctx.font = isFocused ? "bold 10px sans-serif" : "bold 9px sans-serif"
                    const tw = ctx.measureText(txt).width + 10
                    ctx.fillStyle = "rgba(11, 15, 20, 0.94)"
                    ctx.fillRect(px - tw * 0.5, py - 8, tw, 16)
                    ctx.strokeStyle = isFocused ? "#ffffff" : col
                    ctx.lineWidth = isFocused ? 1.5 : 1.0
                    ctx.strokeRect(px - tw * 0.5, py - 8, tw, 16)
                    ctx.fillStyle = col
                    ctx.textAlign = "center"
                    ctx.textBaseline = "middle"
                    ctx.fillText(txt, px, py)
                }
                ctx.restore()
            }

            // Pass 1: non-focused legs underneath
            for (let l = 0; l < legs.length; ++l) {
                if (l !== focusIdx)
                    drawOneLeg(l)
            }
            // Pass 2: focused leg crisp on top!
            if (focusIdx >= 0)
                drawOneLeg(focusIdx)

            // 4. Star Systems & Semantic Zoom Levels
            for (let i = 0; i < sys.length; ++i) {
                const s = sys[i]
                const sx = root.screenX(s.x)
                const sy = root.screenY(s.y)
                if (sx < -80 || sx > width + 80 || sy < -80 || sy > height + 80)
                    continue

                const isSelected = (i === root.selectedSystemIdx)
                const isHovered = (i === root.hoveredSystemIdx)

                // System orbital rings ONLY on selected system (or very deep zoom >= 8.5) so routes stay clean!
                if ((isSelected && root.zoom >= 3.2) || root.zoom >= 8.5) {
                    const planets = s.planets || []
                    const maxR = Math.min(84, 24 + planets.length * 11)
                    ctx.save()
                    ctx.strokeStyle = isSelected ? "rgba(247, 166, 0, 0.45)" : "rgba(63, 162, 222, 0.25)"
                    ctx.lineWidth = 1
                    const rings = Math.min(planets.length, 6)
                    for (let p = 0; p < rings; ++p) {
                        const r = 18 + (p + 1) * ((maxR - 18) / Math.max(1, rings))
                        ctx.beginPath()
                        ctx.arc(sx, sy, r, 0, Math.PI * 2)
                        ctx.stroke()

                        const pl = planets[p]
                        const ang = (p * 1.9 + i * 0.7) % (Math.PI * 2)
                        const px = sx + Math.cos(ang) * r
                        const py = sy + Math.sin(ang) * r
                        ctx.fillStyle = pl.hasBase ? "#5cb85c" : (Number(pl.fertility) > -1 ? "#77cc77" : "#6688aa")
                        ctx.beginPath()
                        ctx.arc(px, py, pl.hasBase ? 4.5 : 3.2, 0, Math.PI * 2)
                        ctx.fill()
                        if (root.zoom >= 4.2 || pl.hasBase || isSelected) {
                            ctx.fillStyle = pl.hasBase ? "#8ce08c" : "#c8d0d8"
                            ctx.font = pl.hasBase ? "bold 9px sans-serif" : "9px sans-serif"
                            ctx.textAlign = "left"
                            ctx.textBaseline = "middle"
                            ctx.fillText(pl.name, px + 6, py)
                        }
                    }
                    if (s.isCx) {
                        ctx.fillStyle = "#f7a600"
                        ctx.fillRect(sx + 10, sy - 14, 7, 7)
                        ctx.font = "bold 9px sans-serif"
                        ctx.fillText(s.cxCode + " STN", sx + 20, sy - 10)
                    }
                    ctx.restore()
                }

                // Base / CX outer rings
                if (s.isCx) {
                    ctx.strokeStyle = "#f7a600"
                    ctx.lineWidth = 1.6
                    ctx.beginPath()
                    ctx.arc(sx, sy, 8, 0, Math.PI * 2)
                    ctx.stroke()
                }
                if (s.hasBase) {
                    ctx.strokeStyle = "#5cb85c"
                    ctx.lineWidth = 1.8
                    ctx.beginPath()
                    ctx.arc(sx, sy, s.isCx ? 11.5 : 8, 0, Math.PI * 2)
                    ctx.stroke()
                }
                if (isSelected || isHovered) {
                    ctx.strokeStyle = isSelected ? "#ffffff" : "#3fa2de"
                    ctx.lineWidth = 1.4
                    ctx.beginPath()
                    ctx.arc(sx, sy, 13, 0, Math.PI * 2)
                    ctx.stroke()
                }

                // Hollow transit ring for jump-through pass-through systems (not landing stops)
                if (transitSysColor[i]) {
                    ctx.fillStyle = "#0e1217"
                    ctx.strokeStyle = transitSysColor[i]
                    ctx.lineWidth = 1.6
                    ctx.beginPath()
                    ctx.arc(sx, sy, 5.5, 0, Math.PI * 2)
                    ctx.fill()
                    ctx.stroke()
                }

                // Star core dot
                ctx.fillStyle = s.isCx ? "#f7a600" : (s.hasBase ? "#5cb85c" : (isHovered ? "#3fa2de" : "#6c7f93"))
                ctx.beginPath()
                ctx.arc(sx, sy, (s.isCx || s.hasBase) ? 4.0 : (root.zoom < 0.6 ? 1.8 : 2.8), 0, Math.PI * 2)
                ctx.fill()

                // System labels (always for CX/Base, fade in for others at region zoom)
                if (s.isCx || s.hasBase || root.zoom >= 1.15 || isSelected || isHovered) {
                    const label = s.isCx ? (s.cxCode + " · " + s.name)
                                : (s.hasBase ? ("★ " + s.name) : s.name)
                    ctx.font = (s.isCx || s.hasBase || isSelected) ? "bold 10px sans-serif" : "9px sans-serif"
                    ctx.fillStyle = s.isCx ? "#f7a600" : (s.hasBase ? "#7be37b" : "#9aa8b6")
                    ctx.textAlign = "center"
                    ctx.textBaseline = "top"
                    ctx.fillText(label, sx, sy + (s.isCx || s.hasBase ? 10 : 5))
                }
            }

            // 5. Live Ship Markers
            for (let k = 0; k < ships.length; ++k) {
                const sh = ships[k]
                const si = Number(sh.systemIdx)
                if (si < 0 || si >= sys.length) continue
                const s = sys[si]
                const sx = root.screenX(s.x) - 10
                const sy = root.screenY(s.y) - 10
                ctx.fillStyle = sh.inFlight ? "#3fa2de" : "#89d4ff"
                ctx.beginPath()
                ctx.moveTo(sx, sy - 5)
                ctx.lineTo(sx + 5, sy + 4)
                ctx.lineTo(sx - 5, sy + 4)
                ctx.closePath()
                ctx.fill()
            }

            // 6. Active Route Stop Number Pins (always on top, clickable)
            let seenCount = {}
            for (let i = 0; i < stops.length; ++i) {
                const st = stops[i]
                const sIdx = Number(st.systemIdx)
                if (sIdx < 0 || sIdx >= sys.length) continue
                const occ = seenCount[sIdx] || 0
                seenCount[sIdx] = occ + 1
                const sx = root.screenX(sys[sIdx].x) + occ * 14
                const sy = root.screenY(sys[sIdx].y) - 16 - occ * 2
                const isSelStop = (Number(st.stopIndex) === root.selectedStopIndex)
                const fill = st.status === "BLOCKED" ? "#e74c3c"
                           : (st.status === "TIGHT" ? "#e6b800" : (isSelStop ? "#f7a600" : "#3fa2de"))
                ctx.fillStyle = fill
                ctx.fillRect(sx - 8, sy - 8, 16, 16)
                ctx.strokeStyle = isSelStop ? "#ffffff" : "#111419"
                ctx.lineWidth = isSelStop ? 2 : 1
                ctx.strokeRect(sx - 8, sy - 8, 16, 16)
                ctx.fillStyle = "#111419"
                ctx.font = "bold 10px sans-serif"
                ctx.textAlign = "center"
                ctx.textBaseline = "middle"
                ctx.fillText(String(Number(st.stopIndex) + 1), sx, sy + 0.5)
            }
        }
    }

    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        acceptedButtons: Qt.LeftButton

        onPressed: function(mouse) {
            root.dragStartX = mouse.x
            root.dragStartY = mouse.y
            root.dragCamX = root.camX
            root.dragCamY = root.camY
            root.dragging = false
        }
        onPositionChanged: function(mouse) {
            root.hoverScreenX = mouse.x
            root.hoverScreenY = mouse.y
            if (pressed) {
                const dx = mouse.x - root.dragStartX
                const dy = mouse.y - root.dragStartY
                if (Math.abs(dx) > 3 || Math.abs(dy) > 3)
                    root.dragging = true
                if (root.dragging) {
                    root.camX = root.dragCamX - dx / Math.max(0.01, root.zoom)
                    root.camY = root.dragCamY + dy / Math.max(0.01, root.zoom)
                    canvas.requestPaint()
                }
            } else {
                const hit = root.findNearestSystem(mouse.x, mouse.y, 16)
                if (hit !== root.hoveredSystemIdx) {
                    root.hoveredSystemIdx = hit
                    canvas.requestPaint()
                }
            }
        }
        onReleased: function(mouse) {
            if (!root.dragging) {
                const stopHit = root.findNearestStopPin(mouse.x, mouse.y)
                if (stopHit >= 0) {
                    root.stopSelected(stopHit)
                    return
                }
                const sysHit = root.findNearestSystem(mouse.x, mouse.y, 18)
                root.selectedSystemIdx = sysHit
            }
            root.dragging = false
        }
        onDoubleClicked: function(mouse) {
            const sysHit = root.findNearestSystem(mouse.x, mouse.y, 20)
            if (sysHit >= 0)
                root.focusSystem(sysHit, Math.max(root.zoom * 2.2, 4.5))
        }
        onWheel: function(wheel) {
            const wxBefore = root.worldX(wheel.x)
            const wyBefore = root.worldY(wheel.y)
            const factor = wheel.angleDelta.y > 0 ? 1.2 : (1.0 / 1.2)
            root.zoom = root.clampZoom(root.zoom * factor)
            root.camX = wxBefore - (wheel.x - root.width * 0.5) / Math.max(0.01, root.zoom)
            root.camY = wyBefore + (wheel.y - root.height * 0.5) / Math.max(0.01, root.zoom)
            canvas.requestPaint()
        }
    }

    // Top-left Map Toolbar
    Rectangle {
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.margins: 6
        implicitHeight: 28
        implicitWidth: toolRow.implicitWidth + 10
        color: Qt.rgba(0.09, 0.11, 0.14, 0.92)
        border.width: 1
        border.color: theme.border

        RowLayout {
            id: toolRow
            anchors.centerIn: parent
            spacing: 4
            ApexButton { text: qsTr("FIT ROUTE"); compact: true; onClicked: root.fitRoute() }
            ApexButton { text: qsTr("HOME"); compact: true; onClicked: root.focusHome() }
            ApexButton { text: qsTr("GALAXY"); compact: true; onClicked: root.fitGalaxy() }
            ApexButton {
                text: root.showAllRoutes ? qsTr("ALL ROUTES: ON") : qsTr("ALL ROUTES")
                compact: true
                primary: root.showAllRoutes
                onClicked: root.showAllRoutes = !root.showAllRoutes
            }
            ApexButton {
                text: "−"
                compact: true
                onClicked: {
                    root.zoom = root.clampZoom(root.zoom / 1.35)
                    canvas.requestPaint()
                }
            }
            ApexButton {
                text: "+"
                compact: true
                onClicked: {
                    root.zoom = root.clampZoom(root.zoom * 1.35)
                    canvas.requestPaint()
                }
            }
            ApexAutoComplete {
                id: mapSearchBox
                Layout.preferredWidth: 140
                items: backend.flightLocationOptions
                placeholderText: qsTr("Jump to system...")
                onPicked: function(value) {
                    if (String(value || "").length > 0) {
                        root.jumpToLocationQuery(value)
                        mapSearchBox.clear()
                    }
                }
            }
        }
    }

    // Top-right Legend & Zoom Readout
    Rectangle {
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.margins: 6
        implicitHeight: 24
        implicitWidth: legendRow.implicitWidth + 12
        color: Qt.rgba(0.09, 0.11, 0.14, 0.88)
        border.width: 1
        border.color: theme.border

        RowLayout {
            id: legendRow
            anchors.centerIn: parent
            spacing: 8
            Label { text: "● CX"; font.pixelSize: 9; font.bold: true; color: theme.accent }
            Label { text: "● BASE"; font.pixelSize: 9; font.bold: true; color: theme.green }
            Label { text: "▲ SHIP"; font.pixelSize: 9; font.bold: true; color: theme.cyan }
            Label {
                text: root.zoom >= 3.5 ? qsTr("SYSTEM %1×").arg(root.zoom.toFixed(1))
                      : (root.zoom >= 0.8 ? qsTr("REGION %1×").arg(root.zoom.toFixed(1))
                                          : qsTr("GALAXY %1×").arg(root.zoom.toFixed(2)))
                font.pixelSize: 9; color: theme.muted
            }
        }
    }

    // Hover Tooltip
    Rectangle {
        visible: root.hoveredSystemIdx >= 0 && !root.dragging && root.hoveredSystemIdx < root.systemsArr().length
        x: Math.min(root.width - width - 8, root.hoverScreenX + 14)
        y: Math.max(38, Math.min(root.height - height - 8, root.hoverScreenY + 14))
        implicitWidth: tipCol.implicitWidth + 12
        implicitHeight: tipCol.implicitHeight + 8
        color: Qt.rgba(0.08, 0.10, 0.13, 0.96)
        border.width: 1
        border.color: theme.cyan

        ColumnLayout {
            id: tipCol
            anchors.centerIn: parent
            spacing: 1
            property var sysObj: (root.hoveredSystemIdx >= 0 && root.hoveredSystemIdx < root.systemsArr().length)
                                 ? root.systemsArr()[root.hoveredSystemIdx] : ({})
            Label {
                text: (tipCol.sysObj.name || "") + " (" + (tipCol.sysObj.naturalId || "") + ")"
                      + (tipCol.sysObj.isCx ? (" · " + tipCol.sysObj.cxCode) : "")
                font.pixelSize: 10; font.bold: true; color: theme.foreground
            }
            Label {
                text: qsTr("%1 planet(s) · double-click to zoom").arg(tipCol.sysObj.planetCount || 0)
                font.pixelSize: 9; color: theme.muted
            }
        }
    }

    // Bottom-left System Detail Drawer (click any system to view planets & + ADD STOP)
    Rectangle {
        id: sysDrawer
        visible: root.selectedSystemIdx >= 0 && root.selectedSystemIdx < root.systemsArr().length
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.margins: 6
        width: 280
        implicitHeight: Math.min(210, drawerCol.implicitHeight + 12)
        color: Qt.rgba(0.10, 0.12, 0.16, 0.96)
        border.width: 1
        border.color: theme.accent

        property var sysObj: (root.selectedSystemIdx >= 0 && root.selectedSystemIdx < root.systemsArr().length)
                             ? root.systemsArr()[root.selectedSystemIdx] : ({})

        ColumnLayout {
            id: drawerCol
            anchors.fill: parent
            anchors.margins: 6
            spacing: 4

            RowLayout {
                Layout.fillWidth: true
                spacing: 4
                Label {
                    Layout.fillWidth: true
                    text: (sysDrawer.sysObj.name || "") + " (" + (sysDrawer.sysObj.naturalId || "") + ")"
                    font.pixelSize: 11; font.bold: true; color: theme.accent
                    elide: Text.ElideRight
                }
                ApexButton {
                    text: qsTr("ZOOM")
                    compact: true
                    onClicked: root.focusSystem(root.selectedSystemIdx, 5.5)
                }
                ApexButton {
                    text: "×"
                    compact: true
                    onClicked: root.selectedSystemIdx = -1
                }
            }

            Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: theme.divider }

            RowLayout {
                Layout.fillWidth: true
                visible: Boolean(sysDrawer.sysObj.isCx)
                spacing: 4
                Label {
                    Layout.fillWidth: true
                    text: "★ " + (sysDrawer.sysObj.cxCode || "") + " Commodity Exchange Station"
                    font.pixelSize: 10; font.bold: true; color: theme.accent
                }
                ApexButton {
                    text: qsTr("+ STOP")
                    primary: true; compact: true
                    onClicked: root.addStopRequested(String(sysDrawer.sysObj.cxCode || ""))
                }
            }

            ListView {
                Layout.fillWidth: true
                Layout.preferredHeight: Math.min(130, ((sysDrawer.sysObj.planets || []).length) * 24)
                clip: true
                model: sysDrawer.sysObj.planets || []
                delegate: RowLayout {
                    required property var modelData
                    width: ListView.view.width
                    height: 24
                    spacing: 4
                    Label {
                        Layout.fillWidth: true
                        text: (modelData.hasBase ? "★ " : "") + modelData.name + " (" + modelData.naturalId + ")"
                        font.pixelSize: 10
                        color: modelData.hasBase ? theme.green : theme.foreground
                        elide: Text.ElideRight
                    }
                    Label {
                        visible: Number(modelData.fertility || -1) > -1
                        text: "F"
                        font.pixelSize: 9; font.bold: true; color: theme.green
                    }
                    ApexButton {
                        text: qsTr("+ STOP")
                        compact: true
                        onClicked: root.addStopRequested(String(modelData.naturalId || ""))
                    }
                }
            }

            Label {
                visible: !sysDrawer.sysObj.isCx && (sysDrawer.sysObj.planets || []).length === 0
                text: qsTr("Sync 04. FINDER Galaxy Index to list planets inside this system.")
                font.pixelSize: 9; color: theme.muted; wrapMode: Text.Wrap
                Layout.fillWidth: true
            }
        }
    }

    // Bottom-right Interactive Route Leg Order Legend
    Rectangle {
        id: legLegend
        objectName: "mapRunLegend"
        visible: Boolean(root.mapData && root.mapData.activeRoute && (root.mapData.activeRoute.legs || []).length > 0)
        anchors.bottom: parent.bottom
        anchors.right: parent.right
        anchors.margins: 6
        implicitWidth: legLegendRow.implicitWidth + 10
        implicitHeight: 24
        color: Qt.rgba(0.09, 0.11, 0.14, 0.92)
        border.width: 1
        border.color: theme.border

        RowLayout {
            id: legLegendRow
            anchors.centerIn: parent
            spacing: 4
            Label {
                text: qsTr("RUN:")
                font.pixelSize: 9; font.bold: true; color: theme.muted
            }
            Rectangle {
                implicitWidth: focusLbl.implicitWidth + 10
                implicitHeight: 16
                color: root.focusSelectedLeg ? "#1b2e3d" : "transparent"
                border.width: 1
                border.color: root.focusSelectedLeg ? theme.cyan : theme.border
                Label {
                    id: focusLbl
                    anchors.centerIn: parent
                    text: root.focusSelectedLeg ? qsTr("FOCUS LEG") : qsTr("ALL LEGS")
                    font.pixelSize: 8; font.bold: true
                    color: root.focusSelectedLeg ? theme.cyan : theme.muted
                }
                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        root.focusSelectedLeg = !root.focusSelectedLeg
                        root.mapControlUsed()
                    }
                }
            }
            Rectangle { implicitWidth: 1; implicitHeight: 12; color: theme.divider }
            Repeater {
                model: (root.mapData && root.mapData.activeRoute) ? (root.mapData.activeRoute.legs || []) : []
                delegate: Rectangle {
                    id: legChip
                    required property int index
                    required property var modelData
                    readonly property var legPalette: ["#f7a600", "#3fa2de", "#4ade80", "#c084fc", "#fb7185", "#38bdf8"]
                    readonly property color chipColor: modelData.tone === "red" ? "#ef4444"
                                                       : legPalette[index % legPalette.length]
                    readonly property bool isSel: index === root.selectedStopIndex
                    implicitWidth: chipLbl.implicitWidth + 10
                    implicitHeight: 16
                    color: isSel ? "#2a3038" : "transparent"
                    border.width: 1
                    border.color: isSel ? "#ffffff" : chipColor

                    Label {
                        id: chipLbl
                        anchors.centerIn: parent
                        text: "L" + (legChip.index + 1) + ": " + (legChip.index + 1) + "→" + (legChip.index + 2)
                              + (legChip.modelData.tone === "red" ? " ✕" : (legChip.modelData.tone === "yellow" ? " ⚠" : ""))
                        font.pixelSize: 9; font.bold: true
                        color: legChip.chipColor
                    }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            root.stopSelected(legChip.index)
                            root.mapControlUsed()
                        }
                    }
                }
            }
        }
    }
}
