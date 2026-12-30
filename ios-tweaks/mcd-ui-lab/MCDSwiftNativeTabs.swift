import SwiftUI
import UIKit

// Actual SwiftUI TabView, following the owner's McDApp design. The view
// hosts empty transparent placeholders; the app's original selected view
// controller remains responsible for all real content and navigation.
@available(iOS 26.0, *)
@MainActor
private final class MCDNativeTabState: ObservableObject {
    struct Item: Identifiable {
        let id: Int
        let title: String
        let symbol: String
    }
    let items: [Item]
    @Published var selection: Int
    @Published private(set) var draggingX: CGFloat?
    @Published private(set) var dragStretch: CGFloat = 1
    // The compact selection lens briefly lifts only after the original
    // controller confirms a real selected-index change. No optimistic nav.
    @Published private(set) var compactLensLifted = false
    @Published private(set) var animatedIndex: Int?
    @Published private(set) var animationStart = Date.distantPast
    private var animationEpoch = 0
    private var panEndedAt = Date.distantPast
    private var settingsRequested = false
    @Published private(set) var glassFallback = false
    var glassFrames: [Int: CGRect] = [:]
    private var lastNotifiedFrames: [Int: CGRect] = [:]
    private let selectAction: (Int) -> Void
    var settingsAction: (() -> Void)?
    var readyAction: (() -> Void)?
    init(items: [Item], selected: Int, selectAction: @escaping (Int) -> Void) {
        self.items = items
        self.selection = selected
        self.selectAction = selectAction
    }
    func activateGlassFallback() {
        guard !glassFallback else { return }
        glassFrames = [:]
        lastNotifiedFrames = [:]
        glassFallback = true
    }
    // A ready signal only for the complete legal button set: finite,
    // at least 44pt, ordered without overlap, vertically aligned.
    // Identical frames never re-notify, and delivery is always async on
    // the main queue, never inside the preference/layout pass itself.
    // Objective-C revalidates model, safe area, window and hit delivery.
    func noteFrames(_ frames: [Int: CGRect]) {
        // Full mode retains the original preference behavior. Compact
        // mode publishes only complete legal measurements: the moving
        // foreground lens can transiently trigger a partial preference
        // pass, which must not destroy the independent hit-area proof.
        // The host also checks compact measurements against current bounds.
        if items.count != 2 { glassFrames = frames }
        guard glassFallback, frames.count == items.count,
              items.count == 2 || frames != lastNotifiedFrames else { return }
        var lastMaxX = -CGFloat.greatestFiniteMagnitude
        var firstMinY: CGFloat?
        var firstHeight: CGFloat?
        for item in items {
            guard let frame = frames[item.id],
                  frame.minX.isFinite, frame.minY.isFinite,
                  frame.width.isFinite, frame.height.isFinite,
                  frame.width >= 44, frame.height >= 44,
                  frame.minX >= lastMaxX - 1 else { return }
            if let firstMinY, let firstHeight {
                guard abs(frame.minY - firstMinY) <= 2,
                      abs(frame.height - firstHeight) <= 2 else { return }
            } else {
                firstMinY = frame.minY
                firstHeight = frame.height
            }
            lastMaxX = frame.maxX
        }
        if items.count == 2 { glassFrames = frames }
        guard frames != lastNotifiedFrames else { return }
        lastNotifiedFrames = frames
        let action = readyAction
        DispatchQueue.main.async { action?() }
    }
    func request(_ index: Int) {
        guard items.contains(where: { $0.id == index }), draggingX == nil,
              Date().timeIntervalSince(panEndedAt) > 0.18, !settingsRequested else { return }
        selectAction(index)
    }
    func requestSettings(_ index: Int) {
        guard index == items.last?.id, draggingX == nil,
              Date().timeIntervalSince(panEndedAt) > 0.18, !settingsRequested,
              let settingsAction else { return }
        settingsRequested = true
        settingsAction()
        DispatchQueue.main.asyncAfter(deadline: .now()+0.8) { [weak self] in self?.settingsRequested = false }
    }
    func beginOrMoveDrag(_ x: CGFloat, velocity: CGFloat) {
        guard !settingsRequested else { return }
        draggingX = x
        dragStretch = 1 + min(0.20, abs(velocity) / 6000)
    }
    var canBeginDrag: Bool { !settingsRequested }
    func endDrag(_ index: Int?) {
        guard draggingX != nil else { return }
        panEndedAt = Date()
        draggingX = nil
        dragStretch = 1
        guard let index, items.contains(where: { $0.id == index }), index != selection,
              !settingsRequested else { return }
        selectAction(index)
    }
    func update(_ index: Int) {
        guard items.contains(where: { $0.id == index }), selection != index else { return }
        selection = index
        animationEpoch += 1
        let epoch = animationEpoch
        animatedIndex = index
        animationStart = Date()
        if items.count == 2 {
            compactLensLifted = true
            // Rapid consecutive selections keep a single lens alive.
            // A stale timer cannot collapse a later selection's lens.
            DispatchQueue.main.asyncAfter(deadline: .now()+0.24) { [weak self] in
                guard let self, self.animationEpoch == epoch else { return }
                self.compactLensLifted = false
            }
        }
        DispatchQueue.main.asyncAfter(deadline: .now()+0.68) { [weak self] in
            guard let self, self.animationEpoch == epoch else { return }
            self.animatedIndex = nil
        }
    }
}

@available(iOS 26.0, *)
private struct MCDGlassFramesKey: PreferenceKey {
    static let defaultValue: [Int: CGRect] = [:]
    static func reduce(value: inout [Int: CGRect], nextValue: () -> [Int: CGRect]) {
        value.merge(nextValue(), uniquingKeysWith: { _, new in new })
    }
}

// Five newly drawn vector pictograms; no screenshots, bitmaps, native
// animation-layer sampling or dependency on the lifetime of original views.
// The 96-point construction grid matches the approved preview; fill is used
// only for the selected destination. Motion is local, brief and optional.
@available(iOS 26.0, *)
private struct MCDBrandTabIcon: View {
    let symbol: String
    let selected: Bool
    let phase: Double
    let reduceMotion: Bool
    private func line(_ points: [CGPoint]) -> Path {
        Path { p in
            guard let first = points.first else { return }
            p.move(to: first)
            for q in points.dropFirst() { p.addLine(to: q) }
        }
    }
    private func point(_ x: CGFloat, _ y: CGFloat) -> CGPoint { CGPoint(x:x,y:y) }
    var body: some View {
        Canvas { context, size in
            var c = context
            c.scaleBy(x: size.width/96, y: size.height/96)
            let ink = selected ? Color(red:0.12,green:0.11,blue:0.08) : Color.primary
            let gold = Color(red:1,green:0.74,blue:0.05)
            let warm = Color(red:1,green:0.85,blue:0.36)
            let inMotion = !reduceMotion && selected && phase >= 0 && phase < 1
            let pulse: CGFloat = inMotion ? CGFloat(sin(Double.pi * phase)) : 0
            let stroke = StrokeStyle(lineWidth: 4.8, lineCap: .round, lineJoin: .round)
            func outline(_ path: Path, _ color: Color? = nil, width: CGFloat = 4.8) {
                c.stroke(path, with: .color(color ?? ink), style: StrokeStyle(lineWidth:width,lineCap:.round,lineJoin:.round))
            }
            func fillSelected(_ path: Path, color: Color = warm) {
                if selected { c.fill(path, with:.color(color)) }
            }
            switch symbol {
            case "house":
                let house = Path { p in
                    p.move(to:point(22,40));p.addLine(to:point(48,18));p.addLine(to:point(74,40))
                    p.addLine(to:point(74,80));p.addLine(to:point(22,80));p.closeSubpath()
                }
                fillSelected(house)
                outline(line([point(13,44),point(48,14),point(83,44)]))
                outline(line([point(23,38),point(23,80),point(73,80),point(73,38)]))
                let arches=Path { p in
                    p.move(to:point(35,68));p.addCurve(to:point(48,68),control1:point(35,36),control2:point(47,36))
                    p.addCurve(to:point(61,68),control1:point(49,36),control2:point(61,36))
                }
                outline(arches,selected ? Color(red:0.78,green:0.43,blue:0.03) : ink,width:5)
                if inMotion {
                    for direction in [CGFloat(-1), CGFloat(1)] {
                        outline(line([point(48+direction*29,20),point(48+direction*(34+4*pulse),13)]),gold.opacity(Double(pulse)),width:2.6)
                    }
                }
            case "ticket":
                let back=Path(ellipseIn:CGRect(x:13,y:46,width:49,height:32))
                fillSelected(back);outline(back)
                let front=Path(ellipseIn:CGRect(x:11,y:33,width:51,height:33))
                fillSelected(front);outline(front)
                var coin = c
                coin.translateBy(x:66,y:44);coin.rotate(by:.degrees(-24))
                let flip: CGFloat = inMotion ? max(0.20,CGFloat(abs(cos(2*Double.pi*phase)))) : 1
                coin.scaleBy(x:flip,y:1);coin.translateBy(x:-66,y:-44)
                let oval=Path(ellipseIn:CGRect(x:51,y:16,width:30,height:56))
                if selected { coin.fill(oval,with:.color(warm)) }
                coin.stroke(oval,with:.color(ink),style:stroke)
                if selected { coin.stroke(line([point(66,25),point(66,62)]),with:.color(gold),style:StrokeStyle(lineWidth:3,lineCap:.round)) }
            case "creditcard":
                let card=Path(roundedRect:CGRect(x:13,y:22,width:70,height:52),cornerRadius:9)
                fillSelected(card,color:gold);outline(card)
                outline(line([point(16,35),point(80,35)]),ink,width:4)
                let chip=Path(roundedRect:CGRect(x:23,y:44,width:17,height:11),cornerRadius:3)
                fillSelected(chip);outline(chip,width:3)
                outline(line([point(53,62),point(72,62)]),ink,width:3)
                if inMotion {
                    var shine=c;shine.clip(to:card)
                    let x=14+70*CGFloat(phase)
                    let stripe=Path { p in
                        p.move(to:point(x-9,23));p.addLine(to:point(x+6,23));p.addLine(to:point(x+21,73));p.addLine(to:point(x+6,73));p.closeSubpath()
                    }
                    shine.fill(stripe,with:.color(Color.white.opacity(0.44)))
                }
            case "bag":
                let bag=Path(roundedRect:CGRect(x:20,y:34,width:57,height:49),cornerRadius:8)
                fillSelected(bag);outline(bag)
                let lift=6*pulse
                let handle=Path { p in
                    p.move(to:point(34,36));p.addCurve(to:point(62,36),control1:point(34,8-lift),control2:point(62,8-lift))
                }
                outline(handle,width:4)
                let smile=Path { p in p.move(to:point(35,53));p.addCurve(to:point(63,53),control1:point(40,65),control2:point(57,65)) }
                outline(smile,selected ? Color(red:0.68,green:0.4,blue:0.02) : ink,width:3)
            case "person":
                let head=Path(ellipseIn:CGRect(x:32,y:13,width:32,height:33))
                fillSelected(head);outline(head)
                let shoulders=Path { p in
                    p.move(to:point(16,76));p.addCurve(to:point(80,76),control1:point(16,52),control2:point(80,52))
                    p.addLine(to:point(80,82));p.addLine(to:point(16,82));p.closeSubpath()
                }
                fillSelected(shoulders);outline(shoulders)
                if inMotion { c.fill(Path(ellipseIn:CGRect(x:36,y:17,width:24,height:23)),with:.color(Color.white.opacity(0.28*Double(pulse)))) }
            default:
                let badge=Path(roundedRect:CGRect(x:22,y:22,width:52,height:52),cornerRadius:14)
                fillSelected(badge);outline(badge)
                outline(line([point(34,48),point(62,48)]))
            }
        }
        .accessibilityHidden(true)
    }
}

@available(iOS 26.0, *)
private struct MCDGlassTabsView: View {
    @ObservedObject var model: MCDNativeTabState
    @Environment(\.accessibilityReduceMotion) private var reduceMotion
    @Environment(\.accessibilityReduceTransparency) private var reduceTransparency
    private func label(_ item: MCDNativeTabState.Item, dragOccupancy: CGFloat) -> some View {
        let selected = model.selection == item.id
        let compact = model.items.count == 2
        let activePreview = compact && model.draggingX != nil
        // Tint is a visual preview under the moving lens, not the selected
        // page. Both items can be tinted while the lens straddles the seam.
        let artworkSelected = activePreview ? dragOccupancy > 0.18 : selected
        let lifted = compact && selected && model.compactLensLifted && !reduceMotion
        let artworkScale: CGFloat = activePreview
            ? (!reduceMotion ? 1 + 0.20 * dragOccupancy : 1)
            : (lifted ? 1.055 : 1)
        return VStack(spacing: 2) {
            TimelineView(.animation(minimumInterval: 1/60, paused: reduceMotion || model.animatedIndex != item.id)) { timeline in
                let phase = model.animatedIndex == item.id ? min(1, max(0,timeline.date.timeIntervalSince(model.animationStart)/0.62)) : 2
                MCDBrandTabIcon(symbol:item.symbol,selected:artworkSelected,phase:activePreview ? 2 : phase,reduceMotion:reduceMotion)
                    .scaleEffect(!activePreview && !reduceMotion && selected && phase < 1 ? 1+CGFloat(0.08*sin(Double.pi*phase)) : 1)
            }
            .frame(width: 32, height: 32)
            Text(item.title)
                .font(.system(size: 11, weight: artworkSelected ? .semibold : .regular))
                .foregroundStyle(compact
                    ? (artworkSelected ? Color(red:0.66,green:0.37,blue:0.02) : Color.primary)
                    : (selected ? Color.primary : Color.secondary))
                .lineLimit(1).minimumScaleFactor(0.75)
        }
        // Scale symbol AND label in drawing only, never the measured frame.
        // Direct tracking follows the finger, including stationary holds.
        .scaleEffect(artworkScale)
        .animation(reduceMotion || activePreview ? nil : .spring(response:0.28,dampingFraction:0.85), value:artworkScale)
        .frame(maxWidth: .infinity, maxHeight: .infinity)
        .contentShape(Rectangle())
    }
    @ViewBuilder private func glassButton(_ item: MCDNativeTabState.Item, dragOccupancy: CGFloat) -> some View {
        if model.items.count == 2 {
            // Compact interaction has one UIKit input owner, not a SwiftUI
            // Button/LongPress competing with an ancestor pan recognizer.
            // Keep independent accessibility actions on the passive artwork.
            if item.id == model.items.last?.id {
                label(item, dragOccupancy: dragOccupancy)
                    .accessibilityLabel(item.title)
                    .accessibilityAddTraits(.isButton)
                    .accessibilityAddTraits(model.selection == item.id ? .isSelected : [])
                    .accessibilityAction { model.request(item.id) }
                    .accessibilityAction(named: Text("插件设置")) { model.requestSettings(item.id) }
            } else {
                label(item, dragOccupancy: dragOccupancy)
                    .accessibilityLabel(item.title)
                    .accessibilityAddTraits(.isButton)
                    .accessibilityAddTraits(model.selection == item.id ? .isSelected : [])
                    .accessibilityAction { model.request(item.id) }
            }
        } else if item.id == model.items.last?.id {
            // One exclusive gesture owns the physical touch; a successful
            // hold must never produce a subsequent ordinary tab activation.
            label(item, dragOccupancy: dragOccupancy)
                .highPriorityGesture(LongPressGesture(minimumDuration: 0.8, maximumDistance: 12)
                    .exclusively(before: TapGesture())
                    .onEnded { result in
                        switch result {
                        case .first(true): model.requestSettings(item.id)
                        case .second: model.request(item.id)
                        default: break
                        }
                    })
                .accessibilityLabel(item.title)
                .accessibilityAddTraits(.isButton)
                .accessibilityAddTraits(model.selection == item.id ? .isSelected : [])
                .accessibilityAction { model.request(item.id) }
                .accessibilityAction(named: Text("插件设置")) { model.requestSettings(item.id) }
        } else {
            Button { model.request(item.id) } label: { label(item, dragOccupancy: dragOccupancy) }
                .buttonStyle(.plain)
                .accessibilityLabel(item.title)
                .accessibilityAddTraits(model.selection == item.id ? .isSelected : [])
        }
    }
    var body: some View {
        GeometryReader { proxy in
            let compact = model.items.count == 2
            let available = max(0, proxy.size.width - 24)
            // Reference: small centered capsule, about 3.15 times its
            // height. Full four/five-tab mode retains its former width.
            let width = compact ? min(available, 202) : available
            let height: CGFloat = 64
            let slotWidth = max(0, (width - 8) / CGFloat(model.items.count))
            let selectedSlot = model.items.firstIndex(where: { $0.id == model.selection }) ?? 0
            let activeDrag = model.draggingX != nil
            let lift = compact && !reduceMotion && (model.compactLensLifted || activeDrag)
            let selectedCenter = 4 + slotWidth * (CGFloat(selectedSlot)+0.5)
            let localDrag = (model.draggingX ?? 0) - (proxy.size.width-width)/2
            let center = activeDrag ? max(4+slotWidth/2,min(width-4-slotWidth/2,localDrag)) : selectedCenter
            let idlePill = max(0,slotWidth-(compact ? 2 : 4))
            // Compact lens expands from its center with slight elastic
            // overshoot. Its geometry never alters the actual tab buttons.
            let stretch: CGFloat = lift ? max(1.28,activeDrag ? min(1.35,model.dragStretch+0.13) : 1) :
                (activeDrag && !reduceMotion ? model.dragStretch : 1)
            let overhang: CGFloat = lift ? 12 : 0
            let pillWidth = max(0,min(width-12+2*overhang,idlePill*stretch))
            let pillHeight = height-(compact ? 8 : 10)+(lift ? 22 : 0)
            let edge: CGFloat = lift ? -overhang : (compact ? 4 : 5)
            let pillX = max(edge,min(width-pillWidth-edge,center-pillWidth/2))
            let selectionFill = Capsule()
                .fill(Color.primary.opacity(reduceTransparency ? 0.17 : (lift ? 0.025 : 0.09)))
                .frame(width:pillWidth,height:pillHeight)
                .offset(x:pillX)
                .animation(reduceMotion || activeDrag ? nil : .spring(response:0.32,dampingFraction:0.86), value:model.selection)
                .animation(reduceMotion || activeDrag ? nil : .spring(response:0.32,dampingFraction:0.82), value:activeDrag)
                .animation(reduceMotion || activeDrag ? nil : .spring(response:0.30,dampingFraction:0.82), value:lift)
                .allowsHitTesting(false)
                .accessibilityHidden(true)
            let surface = ZStack(alignment: .leading) {
                if compact {
                    Color.clear
                        .frame(width:width,height:height)
                        .glassEffect(.regular, in:Capsule())
                        .allowsHitTesting(false)
                        .accessibilityHidden(true)
                    // The lifted artwork may exceed the base capsule, but
                    // its fixed layout envelope never changes button frames.
                    selectionFill.frame(width:width,height:height,alignment:.leading)
                } else {
                    selectionFill
                }
                HStack(spacing: 0) {
                    ForEach(model.items) { item in
                        let itemSlot = model.items.firstIndex(where: { $0.id == item.id }) ?? 0
                        let itemCenter = 4 + slotWidth * (CGFloat(itemSlot)+0.5)
                        // The glyph/label occupies roughly 40pt centered in
                        // the slot. Preview color and scale fall off with the
                        // moving lens's actual overlap of that visual region.
                        let halfArtwork = min(20,slotWidth*0.25)
                        let overlap = max(0,min(itemCenter+halfArtwork,pillX+pillWidth)-max(itemCenter-halfArtwork,pillX))
                        let occupancy = compact && activeDrag && halfArtwork > 0 ? min(1,overlap/(2*halfArtwork)) : 0
                        glassButton(item,dragOccupancy:occupancy)
                            .frame(width: slotWidth, height: height - 8)
                            .background {
                                GeometryReader { child in
                                    Color.clear.preference(key: MCDGlassFramesKey.self,
                                        value: [item.id: child.frame(in: .named("MCDGlassTabSurface"))])
                                }
                            }
                    }
                }
                .padding(4)
                if compact && !reduceTransparency {
                    // The lifted CLEAR native lens is now ABOVE the glyphs
                    // (not behind them). It samples the actual drawn content
                    // beneath, while explicit artwork scale gives the
                    // magnification cue even on a uniform gray backdrop.
                    Color.clear
                        .frame(width:pillWidth,height:pillHeight)
                        .glassEffect(.clear, in:Capsule())
                        .overlay { Capsule().strokeBorder(Color.white.opacity(0.34),lineWidth:0.75) }
                        .shadow(color:Color.black.opacity(lift ? 0.10 : 0),radius:4,x:0,y:2)
                        .opacity(lift ? 1 : 0)
                        .offset(x:pillX)
                        .animation(reduceMotion || activeDrag ? nil : .spring(response:0.32,dampingFraction:0.86), value:model.selection)
                        .animation(reduceMotion || activeDrag ? nil : .spring(response:0.32,dampingFraction:0.82), value:activeDrag)
                        .animation(reduceMotion || activeDrag ? nil : .spring(response:0.30,dampingFraction:0.82), value:lift)
                        .frame(width:width,height:height,alignment:.leading)
                        .allowsHitTesting(false)
                        .accessibilityHidden(true)
                }
            }
            Group {
                if compact {
                    surface
                } else {
                    surface.glassEffect(.regular.interactive(true), in: Capsule())
                }
            }
            .frame(width: width, height: height)
            .position(x: proxy.size.width / 2, y: proxy.size.height / 2)
        }
        .coordinateSpace(name: "MCDGlassTabSurface")
        .onPreferenceChange(MCDGlassFramesKey.self) { model.noteFrames($0) }
    }
}

@available(iOS 26.0, *)
private struct MCDNativeTabsView: View {
    @ObservedObject var model: MCDNativeTabState
    var body: some View {
        if model.glassFallback {
            MCDGlassTabsView(model: model)
        } else {
            TabView(selection: Binding(get: { model.selection }, set: { model.request($0) })) {
                ForEach(model.items) { item in
                    Color.clear
                        .ignoresSafeArea()
                        .tabItem { Label(item.title, systemImage: item.symbol) }
                        .tag(item.id)
                        .toolbar(.visible, for: .tabBar)
                }
            }
            .toolbar(.visible, for: .tabBar)
            .background(Color.clear)
        }
    }
}
// A 2-item glass bar has exactly one physical touch owner. The wrapper only
// delivers initial touches in its existing, measured button rectangles. That
// touch stays with this transparent UIView until ended/cancelled; SwiftUI
// only draws the lens and icons. This avoids the one-shot UIPan shouldBegin
// movement threshold and SwiftUI Button/LongPress arbitration in V63.
@available(iOS 26.0, *)
@MainActor
private final class MCDCompactTabInput: UIView {
    private final class Contact {
        weak var touch: UITouch?
        init(_ touch: UITouch) { self.touch = touch }
    }
    weak var owner: MCDSwiftNativeTabsHost?
    private var trackedTouch: UITouch?
    // Track ALL input contacts, not just the primary one. Once two fingers
    // participate, quarantine the entire sequence until every contact ends
    // or is explicitly cancelled, even if the original primary leaves first.
    // Weak contact identities allow a terminal touch UIKit deallocates
    // during a host interruption to disappear; a still-held finger remains
    // in quarantine. UIKit, not this view, owns active touch lifetimes.
    private var activeTouches: [ObjectIdentifier: Contact] = [:]
    private var quarantined = false
    private var frames: [CGRect] = []
    private weak var gestureWindow: UIWindow?
    private var gestureWindowRect = CGRect.zero
    private var horizontalExcursion: CGFloat = 0
    private var verticalExcursion: CGFloat = 0
    private var slot = 0
    private var start = CGPoint.zero
    private var previous = CGPoint.zero
    private var previousTime: TimeInterval = 0
    private var dragAnchor: CGFloat = 0
    private var dragging = false
    private var consumed = false
    private var epoch = 0

    // State is cleared before calling navigation/settings, because either
    // action can synchronously rebind or remove this host.
    func cancelCurrentTouch() {
        let wasDragging = dragging
        epoch += 1
        trackedTouch = nil
        frames = []
        gestureWindow = nil
        gestureWindowRect = .zero
        horizontalExcursion = 0
        verticalExcursion = 0
        dragging = false
        quarantined = !activeTouches.isEmpty
        consumed = quarantined
        if wasDragging { owner?.compactEndDrag(nil) }
    }
    override func didMoveToWindow() {
        super.didMoveToWindow()
        NotificationCenter.default.removeObserver(self, name:UIApplication.willResignActiveNotification, object:nil)
        if window == nil { cancelCurrentTouch() }
        else {
            NotificationCenter.default.addObserver(self, selector:#selector(willResignActive(_:)),
                name:UIApplication.willResignActiveNotification, object:nil)
        }
    }
    @objc private func willResignActive(_ notification: Notification) { cancelCurrentTouch() }
    private func sameRect(_ a: CGRect, _ b: CGRect) -> Bool {
        abs(a.minX-b.minX) <= 1.5 && abs(a.minY-b.minY) <= 1.5 &&
        abs(a.maxX-b.maxX) <= 1.5 && abs(a.maxY-b.maxY) <= 1.5
    }
    private func stillValid() -> Bool {
        guard trackedTouch != nil, let owner, let window = gestureWindow,
              let wrapper = owner.viewIfLoaded, wrapper.window === window,
              sameRect(gestureWindowRect,wrapper.convert(wrapper.bounds,to:window)),
              let current = owner.compactInputFrames(), frames.count == 2,
              current.count == frames.count else { return false }
        // Ignore harmless subpixel layout jitter, but reject real frame/
        // window changes. The stored rects keep the same gesture geometry.
        return zip(frames,current).allSatisfy { sameRect($0.0,$0.1) }
    }
    // An additional finger can begin outside this transparent receiver.
    // UIKit's event snapshot can expose it even though that finger belongs
    // to a different view. Never retain it (we may not receive its end).
    private func hasOtherActiveContact(_ touch: UITouch, _ event: UIEvent?) -> Bool {
        guard let touchWindow = touch.window, let all = event?.allTouches else { return false }
        return all.contains { other in
            other !== touch && other.window === touchWindow &&
            other.phase != .ended && other.phase != .cancelled
        }
    }
    private func removeContacts(_ touches: Set<UITouch>) {
        for touch in touches { activeTouches.removeValue(forKey:ObjectIdentifier(touch)) }
    }
    private func abortSequence() {
        let wasDragging = dragging
        dragging = false
        consumed = true
        quarantined = !activeTouches.isEmpty
        epoch += 1
        if wasDragging { owner?.compactEndDrag(nil) }
    }
    override func touchesBegan(_ touches: Set<UITouch>, with event: UIEvent?) {
        // UIKit may report a terminal phase when a detached/background
        // view missed the corresponding callback. Prune TERMINAL contacts
        // only, never a still-held contact just because its primary ended.
        activeTouches = activeTouches.filter { entry in
            guard let touch = entry.value.touch else { return false }
            return touch.phase != .ended && touch.phase != .cancelled
        }
        // A UIKit .began on a previously released/reused object identifies
        // a new contact, not a resurrection of its old quarantined sequence.
        // Never remove another still-held contact to admit this one.
        for touch in touches where touch.phase == .began && trackedTouch !== touch {
            activeTouches.removeValue(forKey:ObjectIdentifier(touch))
        }
        if activeTouches.isEmpty {
            if trackedTouch != nil || quarantined { cancelCurrentTouch() }
            quarantined = false
        }
        for touch in touches { activeTouches[ObjectIdentifier(touch)] = Contact(touch) }
        guard trackedTouch == nil, !quarantined, activeTouches.count == 1,
              touches.count == 1 else {
            abortSequence()
            return
        }
        guard let touch = touches.first,
              let owner, let measured = owner.compactInputFrames(),
              let selected = owner.compactSelectedSlot(), let window = owner.view.window,
              measured.count == 2, measured.indices.contains(selected) else { abortSequence(); return }
        guard !hasOtherActiveContact(touch,event) else { abortSequence(); return }
        let point = touch.location(in: owner.view)
        guard let i = measured.firstIndex(where: { $0.contains(point) }) else { abortSequence(); return }
        trackedTouch = touch
        frames = measured
        gestureWindow = window
        gestureWindowRect = owner.view.convert(owner.view.bounds,to:window)
        horizontalExcursion = 0
        verticalExcursion = 0
        slot = i
        start = point
        previous = point
        previousTime = touch.timestamp
        // A drag grabbed on the selected lens preserves the finger offset;
        // a drag begun on the other item follows the finger directly.
        dragAnchor = i == selected ? measured[selected].midX - point.x : 0
        dragging = false
        consumed = false
        epoch += 1
        let started = epoch
        if i == measured.count - 1 {
            DispatchQueue.main.asyncAfter(deadline: .now() + 0.8) { [weak self] in
                guard let self, self.epoch == started, !self.dragging, !self.consumed,
                      !self.quarantined, self.activeTouches.count == 1, self.stillValid(),
                      self.frames[self.slot].contains(self.previous),
                      hypot(self.previous.x-self.start.x,self.previous.y-self.start.y) <= 8 else { return }
                self.consumed = true
                self.owner?.compactRequestSettings(self.slot)
            }
        }
    }
    override func touchesMoved(_ touches: Set<UITouch>, with event: UIEvent?) {
        guard let touch = trackedTouch, touches.contains(touch) else { return }
        guard !hasOtherActiveContact(touch,event) else { abortSequence(); return }
        updateMovement(touch)
    }
    private func updateMovement(_ touch: UITouch) {
        guard !consumed else { return }
        guard stillValid(), let owner else { abortSequence(); return }
        let point = touch.location(in: owner.view)
        let dx = point.x-start.x, dy = point.y-start.y
        // Strict acquisition only, then keep UIKit's original single
        // contact captured even if the finger leaves the visual capsule.
        // Real cancellation, owner/geometry changes and extra contacts still
        // end the gesture. A far-away release may roll back, not a move.
        let horizontal = abs(dx) >= 6 && abs(dx) > 1.35*abs(dy)
        if !dragging {
            if abs(dy) > 24 { abortSequence(); return }
            if horizontal {
                dragging = true
                epoch += 1                 // invalidate the Mine hold timer
            } else if abs(dy) >= 8 || hypot(dx,dy) > 12 {
                abortSequence()           // vertical/ambiguous motion isn't a tap
                return
            }
        } // Once horizontal intent is established, returning through the origin does not re-arbitrate.
        if dragging {
            horizontalExcursion = max(horizontalExcursion,abs(dx))
            verticalExcursion = max(verticalExcursion,abs(dy))
        }
        let dt = touch.timestamp-previousTime
        let velocity: CGFloat = dt > 0 ? (point.x-previous.x)/CGFloat(dt) : 0
        previous = point
        previousTime = touch.timestamp
        guard dragging else { return }
        owner.compactMoveDrag(point.x+dragAnchor, velocity:velocity)
    }
    override func touchesEnded(_ touches: Set<UITouch>, with event: UIEvent?) {
        removeContacts(touches)
        if quarantined || !activeTouches.isEmpty {
            abortSequence()
            if activeTouches.isEmpty || (trackedTouch.map { touches.contains($0) } ?? false) {
                cancelCurrentTouch()
            }
            return
        }
        guard let touch = trackedTouch, touches.contains(touch) else { cancelCurrentTouch(); return }
        guard stillValid(), let owner, !hasOtherActiveContact(touch,event) else { cancelCurrentTouch(); return }
        // Include the last movement if UIKit coalesced the final point into
        // touchesEnded. A quick horizontal flick still follows the same gate.
        updateMovement(touch)
        let point = touch.location(in: owner.view)
        let wasDragging = dragging
        let wasConsumed = consumed
        let tapped = frames[slot].contains(point) &&
            hypot(point.x-start.x,point.y-start.y) <= 8
        let oldSlot = slot
        let bounds = frames.reduce(CGRect.null) { $0.union($1) }
        // The latched drag may cross its start, arc out of the capsule,
        // or reverse repeatedly. Do not re-arbitrate its direction at end.
        // A release very far above/below the bar rolls back safely; a small
        // initial nudge followed by a vertical-only move cannot change tabs.
        let dx = point.x-start.x, dy = point.y-start.y
        let meaningfulDrag = horizontalExcursion >= 24 ||
            (verticalExcursion <= 24 && abs(dx) >= 6 && abs(dx) > 1.35*abs(dy))
        let target: Int? = wasDragging && meaningfulDrag &&
            point.y >= bounds.minY-64 && point.y <= bounds.maxY+64
            ? frames.indices.min(by: { abs(frames[$0].midX-point.x-dragAnchor) < abs(frames[$1].midX-point.x-dragAnchor) })
            : nil
        // Clear first; model.endDrag clears its own visual state before any
        // synchronous onSelect. A return from a settings hold cannot tap.
        epoch += 1
        trackedTouch = nil
        frames = []
        gestureWindow = nil
        gestureWindowRect = .zero
        horizontalExcursion = 0
        verticalExcursion = 0
        dragging = false
        consumed = false
        quarantined = false
        if !wasConsumed {
            if wasDragging { owner.compactEndDrag(target) }
            else if tapped { owner.compactRequest(oldSlot) }
        }
    }
    override func touchesCancelled(_ touches: Set<UITouch>, with event: UIEvent?) {
        removeContacts(touches)
        // A cancellation is terminal for those contacts, not permission to
        // start a new gesture while another contact is still held down.
        cancelCurrentTouch()
    }
}

// Only let UIKit dispatch touches inside SwiftUI's actual native tab bar.
// The rest of the hosting view is transparent and touch-through.
@available(iOS 26.0, *)
private final class MCDNativeTabsPassthroughView: UIControl {
    weak var owner: MCDSwiftNativeTabsHost?
    override func hitTest(_ point: CGPoint, with event: UIEvent?) -> UIView? {
        if let owner, owner.isGlassFallback() {
            guard let frames = owner.glassButtonFrames(), frames.contains(where: { $0.cgRectValue.contains(point) }) else { return nil }
            if owner.usesCompactInput {
                guard !isHidden, alpha > 0.01, isUserInteractionEnabled,
                      self.point(inside: point, with: event) else { return nil }
                return owner.compactHitReceiver(in:self)
            }
            return super.hitTest(point, with: event)
        }
        guard let tabBar = owner?.nativeTabBarView(), tabBar.window === window,
              !tabBar.isHidden, tabBar.alpha > 0.05 else { return nil }
        let rect = tabBar.convert(tabBar.bounds, to: self)
        guard rect.contains(point) else { return nil }
        return super.hitTest(point, with: event)
    }
}

@available(iOS 26.0, *)
@objc(MCDSwiftNativeTabsHost)
@MainActor
final class MCDSwiftNativeTabsHost: UIViewController, UIGestureRecognizerDelegate {
    private let model: MCDNativeTabState
    private var hosting: UIHostingController<MCDNativeTabsView>?
    private var compactInput: MCDCompactTabInput?
    fileprivate var usesCompactInput: Bool { model.glassFallback && model.items.count == 2 }
    private init(model: MCDNativeTabState) {
        self.model = model
        super.init(nibName: nil, bundle: nil)
    }
    @available(*, unavailable)
    required init?(coder: NSCoder) { fatalError("Not used") }

    @objc(createWithTitles:symbols:indexes:selected:onSelect:)
    static func create(titles: [String], symbols: [String], indexes: [NSNumber],
                       selected: Int, onSelect: @escaping (Int) -> Void) -> UIViewController? {
        guard titles.count == symbols.count, titles.count == indexes.count,
              (2...5).contains(titles.count) else { return nil }
        let items = zip(zip(titles, symbols), indexes).map {
            MCDNativeTabState.Item(id: $0.1.intValue, title: $0.0.0, symbol: $0.0.1)
        }
        guard Set(items.map(\.id)).count == items.count,
              items.contains(where: { $0.id == selected }) else { return nil }
        return MCDSwiftNativeTabsHost(model: MCDNativeTabState(items: items, selected: selected, selectAction: onSelect))
    }
    override func loadView() {
        let wrapper = MCDNativeTabsPassthroughView()
        wrapper.owner = self
        wrapper.backgroundColor = .clear
        wrapper.isOpaque = false
        wrapper.clipsToBounds = true
        // Full mode keeps its previous recognizers exactly as before.
        if model.items.count != 2 {
            let pan = UIPanGestureRecognizer(target: self, action: #selector(handleGlassPan(_:)))
            pan.maximumNumberOfTouches = 1
            pan.cancelsTouchesInView = true
            pan.delaysTouchesBegan = false
            pan.delaysTouchesEnded = false
            pan.delegate = self
            wrapper.addGestureRecognizer(pan)
        }
        view = wrapper
    }

    // UIKit's pan recognizer wins only a real horizontal movement, so an
    // ordinary SwiftUI click or the existing Mine long-press remains intact.
    // Only a completed pan requests a navigation change, using measured
    // button frames; cancellation never changes the real selected page.
    func gestureRecognizerShouldBegin(_ gestureRecognizer: UIGestureRecognizer) -> Bool {
        guard let pan = gestureRecognizer as? UIPanGestureRecognizer,
              model.glassFallback, model.canBeginDrag, let frames = glassButtonFrames() else { return false }
        let velocity = pan.velocity(in:view)
        let delta = pan.translation(in:view)
        let location = pan.location(in:view)
        let start = CGPoint(x: location.x-delta.x, y: location.y-delta.y)
        return abs(velocity.x) > 1.35*abs(velocity.y) && abs(delta.x) >= 8 &&
            frames.contains(where: { $0.cgRectValue.contains(start) })
    }
    @objc private func handleGlassPan(_ pan: UIPanGestureRecognizer) {
        guard let root = hosting?.viewIfLoaded, let frames = glassButtonFrames(), frames.count == model.items.count else {
            model.endDrag(nil); return
        }
        let local = pan.location(in:root)
        switch pan.state {
        case .began, .changed:
            model.beginOrMoveDrag(local.x, velocity:pan.velocity(in:root).x)
        case .ended:
            let point=pan.location(in:view)
            // Require release near the actual bar; horizontal overshoot
            // clamps to nearest endpoint, vertical departure cancels.
            let bounds = frames.map { $0.cgRectValue }.reduce(CGRect.null) { $0.union($1) }
            guard point.y >= bounds.minY-24, point.y <= bounds.maxY+24,
                  let nearest = frames.indices.min(by:{ abs(frames[$0].cgRectValue.midX-point.x) < abs(frames[$1].cgRectValue.midX-point.x) }) else {
                model.endDrag(nil); return
            }
            model.endDrag(model.items[nearest].id)
        case .cancelled, .failed: model.endDrag(nil)
        default: break
        }
    }
    override func viewDidLoad() {
        super.viewDidLoad()
        let child = UIHostingController(rootView: MCDNativeTabsView(model: model))
        child.safeAreaRegions = []
        addChild(child)
        child.view.backgroundColor = .clear
        child.view.isOpaque = false
        child.view.autoresizingMask = [.flexibleWidth, .flexibleHeight]
        child.view.frame = view.bounds
        view.addSubview(child.view)
        child.didMove(toParent: self)
        hosting = child
        if model.items.count == 2 {
            let input = MCDCompactTabInput(frame:view.bounds)
            input.owner = self
            input.backgroundColor = .clear
            input.isOpaque = false
            input.autoresizingMask = [.flexibleWidth, .flexibleHeight]
            input.isMultipleTouchEnabled = true
            input.isAccessibilityElement = false
            input.accessibilityElementsHidden = true
            input.isUserInteractionEnabled = usesCompactInput
            view.addSubview(input)
            compactInput = input
        }
    }

    fileprivate func compactHitReceiver(in wrapper: UIView) -> UIView? {
        guard usesCompactInput, viewIfLoaded === wrapper,
              let input = compactInput, input.superview === wrapper,
              !input.isHidden, input.isUserInteractionEnabled else { return nil }
        return input
    }
    fileprivate func compactInputFrames() -> [CGRect]? {
        guard usesCompactInput, let wrapper = viewIfLoaded, let window = wrapper.window,
              window.isKeyWindow, !wrapper.isHidden, wrapper.alpha > 0.05,
              wrapper.isUserInteractionEnabled,
              UIApplication.shared.applicationState == .active,
              compactHitReceiver(in:wrapper) != nil,
              let frames = glassButtonFrames(), frames.count == 2 else { return nil }
        return frames.map { $0.cgRectValue }
    }
    fileprivate func compactSelectedSlot() -> Int? {
        guard usesCompactInput, model.canBeginDrag else { return nil }
        return model.items.firstIndex(where: { $0.id == model.selection })
    }
    fileprivate func compactMoveDrag(_ x: CGFloat, velocity: CGFloat) {
        guard usesCompactInput, model.canBeginDrag, x.isFinite, velocity.isFinite,
              let root = hosting?.viewIfLoaded else { return }
        let local = root.convert(CGPoint(x:x,y:0), from:view)
        model.beginOrMoveDrag(local.x, velocity:velocity)
    }
    fileprivate func compactEndDrag(_ slot: Int?) {
        model.endDrag(slot.flatMap { model.items.indices.contains($0) ? model.items[$0].id : nil })
    }
    fileprivate func compactRequest(_ slot: Int) {
        guard usesCompactInput, model.items.indices.contains(slot) else { return }
        model.request(model.items[slot].id)
    }
    fileprivate func compactRequestSettings(_ slot: Int) {
        guard usesCompactInput, model.items.indices.contains(slot) else { return }
        model.requestSettings(model.items[slot].id)
    }
    @objc(setSelectedIndex:)
    func setSelectedIndex(_ index: Int) {
        if model.selection != index { compactInput?.cancelCurrentTouch() }
        model.update(index)
    }

    @objc(setSettingsAction:)
    func setSettingsAction(_ action: @escaping () -> Void) { model.settingsAction = action }

    @objc(setReadyAction:)
    func setReadyAction(_ action: @escaping () -> Void) { model.readyAction = action }

    @objc(activateGlassFallback)
    func activateGlassFallback() {
        model.activateGlassFallback()
        compactInput?.isUserInteractionEnabled = usesCompactInput
    }

    @objc(isGlassFallback)
    func isGlassFallback() -> Bool { model.glassFallback }

    @objc(glassButtonFrames)
    func glassButtonFrames() -> [NSValue]? {
        guard model.glassFallback, viewIfLoaded?.window != nil,
              let root = hosting?.viewIfLoaded, model.glassFrames.count == model.items.count else { return nil }
        var frames: [NSValue] = []
        var last = -CGFloat.greatestFiniteMagnitude
        var firstMinY: CGFloat?
        var firstHeight: CGFloat?
        for item in model.items {
            guard let frame = model.glassFrames[item.id] else { return nil }
            if usesCompactInput {
                // This only validates the real measured rectangles against
                // the fixed compact drawing layout; it never invents hit
                // areas. A resized host must supply fresh measurements.
                let width = min(max(0,root.bounds.width-24),202)
                let slotWidth = (width-8)/2
                let expectedX = (root.bounds.width-width)/2+4+CGFloat(frames.count)*slotWidth
                guard abs(frame.minX-expectedX) <= 2, abs(frame.width-slotWidth) <= 2,
                      abs(frame.midY-root.bounds.midY) <= 2, abs(frame.height-56) <= 2 else { return nil }
            }
            let rect = root.convert(frame, to: view)
            guard rect.minX.isFinite, rect.minY.isFinite,
                  rect.width.isFinite, rect.height.isFinite,
                  rect.width >= 44, rect.height >= 44, rect.minX >= last - 1,
                  view.bounds.insetBy(dx: -1, dy: -1).contains(rect) else { return nil }
            if let firstMinY, let firstHeight {
                guard abs(rect.minY - firstMinY) <= 2,
                      abs(rect.height - firstHeight) <= 2 else { return nil }
            } else {
                firstMinY = rect.minY
                firstHeight = rect.height
            }
            last = rect.maxX
            frames.append(NSValue(cgRect: rect))
        }
        return frames
    }

    @objc(nativeTabBarView)
    func nativeTabBarView() -> UITabBar? {
        guard !model.glassFallback, let root = hosting?.viewIfLoaded else { return nil }
        var bars: [UITabBar] = []
        var budget = 1500
        func visit(_ view: UIView, _ depth: Int) {
            guard budget > 0, depth < 24, bars.count < 2 else { return }
            budget -= 1
            if let bar = view as? UITabBar { bars.append(bar); return }
            for child in view.subviews { visit(child, depth + 1) }
        }
        visit(root, 0)
        guard bars.count == 1, bars[0].items?.count == model.items.count else { return nil }
        return bars[0]
    }
}
