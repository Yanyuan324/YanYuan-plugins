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
    private let selectAction: (Int) -> Void
    init(items: [Item], selected: Int, selectAction: @escaping (Int) -> Void) {
        self.items = items
        self.selection = selected
        self.selectAction = selectAction
    }
    func request(_ index: Int) {
        guard items.contains(where: { $0.id == index }) else { return }
        selectAction(index)
    }
    func update(_ index: Int) {
        guard items.contains(where: { $0.id == index }), selection != index else { return }
        selection = index
    }
}

@available(iOS 26.0, *)
private struct MCDNativeTabsView: View {
    @ObservedObject var model: MCDNativeTabState
    var body: some View {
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

// Only let UIKit dispatch touches inside SwiftUI's actual native tab bar.
// The rest of the hosting view is transparent and touch-through.
@available(iOS 26.0, *)
private final class MCDNativeTabsPassthroughView: UIControl {
    weak var owner: MCDSwiftNativeTabsHost?
    override func hitTest(_ point: CGPoint, with event: UIEvent?) -> UIView? {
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

    @objc(nativeTabBarView)
    func nativeTabBarView() -> UITabBar? {
        guard let root = hosting?.viewIfLoaded else { return nil }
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
