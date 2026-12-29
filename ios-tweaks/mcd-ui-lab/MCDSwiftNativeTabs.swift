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
    @Published private(set) var nativeIcons: [Int: UIImage] = [:]
    @Published private(set) var glassFallback = false
    var glassFrames: [Int: CGRect] = [:]
    private let selectAction: (Int) -> Void
    var settingsAction: (() -> Void)?
    init(items: [Item], selected: Int, selectAction: @escaping (Int) -> Void) {
        self.items = items
        self.selection = selected
        self.selectAction = selectAction
    }
    func activateGlassFallback() {
        guard !glassFallback else { return }
        glassFrames = [:]
        glassFallback = true
    }
    func request(_ index: Int) {
        guard items.contains(where: { $0.id == index }) else { return }
        selectAction(index)
    }
    func requestSettings(_ index: Int) {
        guard index == items.last?.id, let settingsAction else { return }
        settingsAction()
    }
    func setNativeIcon(_ image: UIImage, index: Int) {
        guard items.contains(where: { $0.id == index }) else { return }
        nativeIcons[index] = image
    }
    func update(_ index: Int) {
        guard items.contains(where: { $0.id == index }), selection != index else { return }
        selection = index
    }
}

@available(iOS 26.0, *)
private struct MCDGlassFramesKey: PreferenceKey {
    static let defaultValue: [Int: CGRect] = [:]
    static func reduce(value: inout [Int: CGRect], nextValue: () -> [Int: CGRect]) {
        value.merge(nextValue(), uniquingKeysWith: { _, new in new })
    }
}

@available(iOS 26.0, *)
private struct MCDGlassTabsView: View {
    @ObservedObject var model: MCDNativeTabState
    @Environment(\.accessibilityReduceMotion) private var reduceMotion
    @Environment(\.accessibilityReduceTransparency) private var reduceTransparency
    private func label(_ item: MCDNativeTabState.Item) -> some View {
        let selected = model.selection == item.id
        return VStack(spacing: 2) {
            Group {
                if let artwork = model.nativeIcons[item.id] {
                    Image(uiImage: artwork)
                        .renderingMode(.original)
                        .resizable()
                        .scaledToFit()
                } else {
                    Image(systemName: item.symbol)
                        .font(.system(size: 23, weight: .medium))
                        .symbolVariant(selected ? .fill : .none)
                        .foregroundStyle(Color.primary)
                }
            }
            .frame(width: 32, height: 32)
            .scaleEffect(selected && !reduceMotion ? 1.035 : 1.0)
            .animation(reduceMotion ? nil : .spring(response: 0.28, dampingFraction: 0.70), value: selected)
            Text(item.title)
                .font(.system(size: 11, weight: selected ? .semibold : .regular))
                .foregroundStyle(selected ? Color.primary : Color.secondary)
                .lineLimit(1).minimumScaleFactor(0.75)
        }
        .frame(maxWidth: .infinity, maxHeight: .infinity)
        .contentShape(Rectangle())
    }
    @ViewBuilder private func glassButton(_ item: MCDNativeTabState.Item) -> some View {
        if item.id == model.items.last?.id {
            // One exclusive gesture owns the physical touch; a successful
            // hold must never produce a subsequent ordinary tab activation.
            label(item)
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
            Button { model.request(item.id) } label: { label(item) }
                .buttonStyle(.plain)
                .accessibilityLabel(item.title)
                .accessibilityAddTraits(model.selection == item.id ? .isSelected : [])
        }
    }
    var body: some View {
        GeometryReader { proxy in
            let width = max(0, proxy.size.width - 24)
            let height: CGFloat = 64
            let slotWidth = max(0, (width - 8) / CGFloat(model.items.count))
            let selectedSlot = model.items.firstIndex(where: { $0.id == model.selection }) ?? 0
            ZStack(alignment: .leading) {
                // One material for the entire navigation surface; a single
                // moving selection indicator, not a second layer of glass.
                Capsule()
                    .fill(Color.primary.opacity(reduceTransparency ? 0.17 : 0.09))
                    .frame(width: max(0, slotWidth - 4), height: height - 10)
                    .offset(x: 6 + slotWidth * CGFloat(selectedSlot))
                    .animation(reduceMotion ? nil : .spring(response: 0.32, dampingFraction: 0.86), value: model.selection)
                    .allowsHitTesting(false)
                    .accessibilityHidden(true)
                HStack(spacing: 0) {
                    ForEach(model.items) { item in
                        glassButton(item)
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
            }
            .glassEffect(.regular.interactive(true), in: Capsule())
            .frame(width: width, height: height)
            .position(x: proxy.size.width / 2, y: proxy.size.height / 2)
        }
        .coordinateSpace(name: "MCDGlassTabSurface")
        .onPreferenceChange(MCDGlassFramesKey.self) { model.glassFrames = $0 }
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
// Only let UIKit dispatch touches inside SwiftUI's actual native tab bar.
// The rest of the hosting view is transparent and touch-through.
@available(iOS 26.0, *)
private final class MCDNativeTabsPassthroughView: UIControl {
    weak var owner: MCDSwiftNativeTabsHost?
    override func hitTest(_ point: CGPoint, with event: UIEvent?) -> UIView? {
        if let owner, owner.isGlassFallback() {
            guard let frames = owner.glassButtonFrames(), frames.contains(where: { $0.cgRectValue.contains(point) }) else { return nil }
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
final class MCDSwiftNativeTabsHost: UIViewController {
    private let model: MCDNativeTabState
    private var hosting: UIHostingController<MCDNativeTabsView>?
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
        view = wrapper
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
    }
    @objc(setSelectedIndex:)
    func setSelectedIndex(_ index: Int) { model.update(index) }

    @objc(setNativeIcon:forIndex:)
    func setNativeIcon(_ image: UIImage, forIndex index: Int) { model.setNativeIcon(image, index: index) }

    @objc(setSettingsAction:)
    func setSettingsAction(_ action: @escaping () -> Void) { model.settingsAction = action }

    @objc(activateGlassFallback)
    func activateGlassFallback() { model.activateGlassFallback() }

    @objc(isGlassFallback)
    func isGlassFallback() -> Bool { model.glassFallback }

    @objc(glassButtonFrames)
    func glassButtonFrames() -> [NSValue]? {
        guard model.glassFallback, viewIfLoaded?.window != nil,
              let root = hosting?.viewIfLoaded, model.glassFrames.count == model.items.count else { return nil }
        var frames: [NSValue] = []
        var last = -CGFloat.greatestFiniteMagnitude
        for item in model.items {
            guard let frame = model.glassFrames[item.id] else { return nil }
            let rect = root.convert(frame, to: view)
            guard rect.width >= 44, rect.height >= 44, rect.minX >= last - 1,
                  view.bounds.insetBy(dx: -1, dy: -1).contains(rect) else { return nil }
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
