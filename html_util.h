#pragma once
#include <memory>
#include <Wt/WText.h>
#include <Wt/WLineEdit.h>
#include <Wt/WContainerWidget.h>
#include <Wt/WBreak.h>
#include <Wt/WTable.h>
#include <Wt/WAnchor.h>
#include <string>
#include <cstdint>

/**
 * @brief make a simple wtext object
 * 
 * @param in  the text
 * @return the wText unique_ptr
 */
std::unique_ptr<Wt::WText> wText(const std::string &in);

/****
 * Create an input with a label
 * @param parent the host
 * @param labelText the label for the input
 * @param isPassword true if should be a password field
 * @return a pointer to the added input
 */
//Wt::WLineEdit* add_line_edit(Wt::WContainerWidget* parent, const std::string& labelText, const std::string& value = "", bool isPassword = false, bool isEditable = true);
Wt::WLineEdit* add_line_edit(Wt::WContainerWidget* parent, const Wt::WString& labelText, const std::string& value = "", bool isPassword = false, bool isEditable = true);

/***
 * @brief add a <br/> element
 */
std::unique_ptr<Wt::WBreak> wBr();

/****
 * @brief add text to a table
 * @param table the table
 * @param x the cell x coordinate
 * @param y the cell y coordinate
 * @param label the text to add
 * @return a pointer to the text element
 */
Wt::WText* add_text(Wt::WTable* table, uint16_t x, uint16_t y, const std::string& label);
/****
 * @brief add a link to a table
 * @param table the table
 * @param x the cell x coordinate
 * @param y the cell y coordinate
 * @param label the text to add
 * @param type the link type
 * @param url the url to go to
 * @return a pointer to the text element
 */
Wt::WAnchor* add_link(Wt::WTable* table, uint16_t x, uint16_t y, const std::string& label, 
        const Wt::LinkType& type, const std::string& url);

/****
 * @brief get the text in a particular cell
 * @param table the table
 * @param x
 * @param y
 * @return the text
 */
std::string get_cell_value(Wt::WTable *table, size_t x, size_t y);
