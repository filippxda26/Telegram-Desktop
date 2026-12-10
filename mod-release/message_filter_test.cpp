#include "history/view/history_view_message_filter.h"

#include <cstdlib>

int main() {
	using HistoryView::MessageFilter;
	const auto rules = MessageFilter::Compile(
		QStringLiteral("Бог\nСвященное Писание\nGod\n~^chapter [0-9]+$"),
		QStringLiteral("история\n~^quote:"));
	if (!rules
		|| !rules->matches(QStringLiteral("Сказал: БОГ!"))
		|| !rules->matches(QStringLiteral("«СВЯЩЕННОЕ ПИСАНИЕ»"))
		|| !rules->matches(QStringLiteral("God."))
		|| !rules->matches(QStringLiteral("CHAPTER 25"))
		|| rules->matches(QStringLiteral("богатый"))
		|| rules->matches(QStringLiteral("сверхбог"))
		|| rules->matches(QStringLiteral("Godmother"))
		|| rules->matches(QStringLiteral("x_God"))
		|| rules->matches(QStringLiteral("God\u0301"))
		|| rules->matches(QStringLiteral("история. Бог."))
		|| rules->matches(QStringLiteral("Quote: God"))
		|| MessageFilter::Compile(QStringLiteral("~("), {})) {
		return EXIT_FAILURE;
	}
	return EXIT_SUCCESS;
}
