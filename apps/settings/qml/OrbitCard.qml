import NashiKit

// Carte d'Orbite : un voile d'accent posé sur le ciel, sans bloc opaque
NCard {
    radius: 28
    color: Theme.withAlpha(Theme.accentColor, Theme.darkMode ? 0.055 : 0.1)
    border.width: 1
    border.color: Theme.withAlpha(Theme.accentColor, Theme.darkMode ? 0.16 : 0.45)
}
