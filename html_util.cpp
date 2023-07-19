#include "html_util.h"
#include <Wt/WLabel.h>

std::unique_ptr<Wt::WText> wText(const std::string &in)
{
    return std::make_unique<Wt::WText>(in);
}

Wt::WLineEdit* add_line_edit(Wt::WContainerWidget* parent, const Wt::WString& labelText, const std::string& value, 
        bool isPassword, bool isEditable)
{
    auto input = parent->addWidget(std::make_unique<Wt::WLineEdit>());
    if (isPassword)
        input->setEchoMode(Wt::EchoMode::Password);
    if (!isEditable)
        input->setDisabled(true);
    if (!value.empty())
        input->setText(value);
    input->setStyleClass("w3-input");
    auto label = parent->addWidget(std::make_unique<Wt::WLabel>(labelText));
    label->setBuddy(input);
    label->setStyleClass("w3-label w3-validate");
    return input;
}

/*
Wt::WLineEdit* add_line_edit(Wt::WContainerWidget* parent, const std::string& labelText, const std::string& value, 
        bool isPassword, bool isEditable)
{
    return add_line_edit(parent, labelText, value, isPassword, isEditable);
}
*/

std::unique_ptr<Wt::WBreak> wBr() { return std::make_unique<Wt::WBreak>(); }

Wt::WText* add_text(Wt::WTable* table, uint16_t x, uint16_t y, const std::string& label)
{
    return table->elementAt(x, y)->addWidget(std::make_unique<Wt::WText>(label));
}

Wt::WAnchor* add_link(Wt::WTable* table, uint16_t x, uint16_t y, const std::string& label, 
        const Wt::LinkType& type, const std::string& url)
{
    return table->elementAt(x, y)->addWidget(std::make_unique<Wt::WAnchor>(
            Wt::WLink(type, url), label));
}

std::string get_cell_value(Wt::WTable *table, size_t x, size_t y)
{
    Wt::WTableCell *cell = table->elementAt(x, y);
    Wt::WWidget *widget = cell->widget(0);
    Wt::WLineEdit *edit = (Wt::WLineEdit *)widget;
    return edit->text().toUTF8();
}

