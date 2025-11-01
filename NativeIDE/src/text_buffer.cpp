#include "text_buffer.h"
#include <algorithm>
#include <sstream>

TextBuffer::TextBuffer() {
    // Start with one empty line
    m_lines.emplace_back(L"");
}

TextBuffer::~TextBuffer() = default;

void TextBuffer::Clear() {
    m_lines.clear();
    m_lines.emplace_back(L"");
    ClearUndoHistory();
}

void TextBuffer::SetText(const std::wstring& text) {
    m_lines.clear();
    
    std::vector<std::wstring> lines;
    SplitLines(text, lines);
    
    for (const auto& line : lines) {
        m_lines.emplace_back(line);
    }
    
    if (m_lines.empty()) {
        m_lines.emplace_back(L"");
    }
    
    ClearUndoHistory();
}

std::wstring TextBuffer::GetText() const {
    if (m_lines.empty()) {
        return L"";
    }
    
    std::wstring result;
    for (size_t i = 0; i < m_lines.size(); ++i) {
        result += m_lines[i].content;
        if (i < m_lines.size() - 1) {
            result += L"\r\n";  // Windows line endings
        }
    }
    
    return result;
}

std::wstring TextBuffer::GetText(size_t startLine, size_t startColumn, size_t endLine, size_t endColumn) const {
    if (startLine >= m_lines.size() || endLine >= m_lines.size()) {
        return L"";
    }
    
    if (startLine == endLine) {
        // Single line selection
        const auto& line = m_lines[startLine].content;
        size_t start = std::min(startColumn, line.length());
        size_t end = std::min(endColumn, line.length());
        
        if (start >= end) {
            return L"";
        }
        
        return line.substr(start, end - start);
    } else {
        // Multi-line selection
        std::wstring result;
        
        // First line
        const auto& firstLine = m_lines[startLine].content;
        size_t start = std::min(startColumn, firstLine.length());
        result += firstLine.substr(start) + L"\r\n";
        
        // Middle lines
        for (size_t i = startLine + 1; i < endLine; ++i) {
            result += m_lines[i].content + L"\r\n";
        }
        
        // Last line
        const auto& lastLine = m_lines[endLine].content;
        size_t end = std::min(endColumn, lastLine.length());
        result += lastLine.substr(0, end);
        
        return result;
    }
}

size_t TextBuffer::GetLineCount() const {
    return m_lines.size();
}

std::wstring TextBuffer::GetLine(size_t line) const {
    if (line < m_lines.size()) {
        return m_lines[line].content;
    }
    return L"";
}

void TextBuffer::SetLine(size_t line, const std::wstring& content) {
    EnsureLineExists(line);
    
    UndoAction action(UndoAction::Replace, line, 0, line, m_lines[line].content.length(),
                     content, m_lines[line].content);
    PushUndoAction(action);
    
    m_lines[line].content = content;
    MarkLineDirty(line);
}

void TextBuffer::InsertLine(size_t line, const std::wstring& content) {
    if (line > m_lines.size()) {
        line = m_lines.size();
    }
    
    UndoAction action(UndoAction::Insert, line, 0, line, 0, content + L"\n");
    PushUndoAction(action);
    
    m_lines.insert(m_lines.begin() + line, TextLine(content));
}

void TextBuffer::DeleteLine(size_t line) {
    if (line < m_lines.size()) {
        UndoAction action(UndoAction::Delete, line, 0, line + 1, 0, L"", m_lines[line].content + L"\n");
        PushUndoAction(action);
        
        m_lines.erase(m_lines.begin() + line);
        
        if (m_lines.empty()) {
            m_lines.emplace_back(L"");
        }
    }
}

void TextBuffer::InsertText(size_t line, size_t column, const std::wstring& text) {
    EnsureLineExists(line);
    
    std::vector<std::wstring> insertLines;
    SplitLines(text, insertLines);
    
    if (insertLines.empty()) {
        return;
    }
    
    UndoAction action(UndoAction::Insert, line, column, line, column, text);
    PushUndoAction(action);
    
    auto& targetLine = m_lines[line].content;
    column = std::min(column, targetLine.length());
    
    if (insertLines.size() == 1) {
        // Single line insertion
        targetLine.insert(column, insertLines[0]);
        MarkLineDirty(line);
    } else {
        // Multi-line insertion
        std::wstring beforeInsert = targetLine.substr(0, column);
        std::wstring afterInsert = targetLine.substr(column);
        
        // Replace current line with first part + first inserted line
        targetLine = beforeInsert + insertLines[0];
        MarkLineDirty(line);
        
        // Insert middle lines
        for (size_t i = 1; i < insertLines.size() - 1; ++i) {
            m_lines.insert(m_lines.begin() + line + i, TextLine(insertLines[i]));
        }
        
        // Insert last line + remaining part
        m_lines.insert(m_lines.begin() + line + insertLines.size() - 1, 
                      TextLine(insertLines.back() + afterInsert));
    }
}

void TextBuffer::DeleteText(size_t startLine, size_t startColumn, size_t endLine, size_t endColumn) {
    if (startLine >= m_lines.size() || endLine >= m_lines.size()) {
        return;
    }
    
    std::wstring deletedText = GetText(startLine, startColumn, endLine, endColumn);
    UndoAction action(UndoAction::Delete, startLine, startColumn, endLine, endColumn, L"", deletedText);
    PushUndoAction(action);
    
    if (startLine == endLine) {
        // Single line deletion
        auto& line = m_lines[startLine].content;
        size_t start = std::min(startColumn, line.length());
        size_t end = std::min(endColumn, line.length());
        
        if (start < end) {
            line.erase(start, end - start);
            MarkLineDirty(startLine);
        }
    } else {
        // Multi-line deletion
        auto& firstLine = m_lines[startLine].content;
        auto& lastLine = m_lines[endLine].content;
        
        size_t start = std::min(startColumn, firstLine.length());
        size_t end = std::min(endColumn, lastLine.length());
        
        // Combine remaining parts of first and last lines
        std::wstring newContent = firstLine.substr(0, start) + lastLine.substr(end);
        
        // Delete lines in between (including last line)
        m_lines.erase(m_lines.begin() + startLine + 1, m_lines.begin() + endLine + 1);
        
        // Update first line
        m_lines[startLine].content = newContent;
        MarkLineDirty(startLine);
    }
}

void TextBuffer::ReplaceText(size_t startLine, size_t startColumn, size_t endLine, size_t endColumn, const std::wstring& newText) {
    std::wstring originalText = GetText(startLine, startColumn, endLine, endColumn);
    UndoAction action(UndoAction::Replace, startLine, startColumn, endLine, endColumn, newText, originalText);
    PushUndoAction(action);
    
    DeleteText(startLine, startColumn, endLine, endColumn);
    InsertText(startLine, startColumn, newText);
}

void TextBuffer::PushUndoAction(const UndoAction& action) {
    m_undoStack.push_back(action);
    m_redoStack.clear();  // Clear redo stack when new action is performed
    
    TrimUndoStack();
}

bool TextBuffer::Undo() {
    if (m_undoStack.empty()) {
        return false;
    }
    
    UndoAction action = m_undoStack.back();
    m_undoStack.pop_back();
    m_redoStack.push_back(action);
    
    ApplyUndoAction(action, true);
    return true;
}

bool TextBuffer::Redo() {
    if (m_redoStack.empty()) {
        return false;
    }
    
    UndoAction action = m_redoStack.back();
    m_redoStack.pop_back();
    m_undoStack.push_back(action);
    
    ApplyUndoAction(action, false);
    return true;
}

void TextBuffer::ClearUndoHistory() {
    m_undoStack.clear();
    m_redoStack.clear();
}

void TextBuffer::MarkLineDirty(size_t line) {
    if (line < m_lines.size()) {
        m_lines[line].isDirty = true;
    }
}

void TextBuffer::SetLineSyntaxColors(size_t line, const std::vector<uint32_t>& colors) {
    if (line < m_lines.size()) {
        m_lines[line].syntaxColors = colors;
        m_lines[line].isDirty = false;
    }
}

const std::vector<uint32_t>& TextBuffer::GetLineSyntaxColors(size_t line) const {
    static std::vector<uint32_t> empty;
    if (line < m_lines.size()) {
        return m_lines[line].syntaxColors;
    }
    return empty;
}

bool TextBuffer::IsLineDirty(size_t line) const {
    if (line < m_lines.size()) {
        return m_lines[line].isDirty;
    }
    return false;
}

std::vector<TextBuffer::SearchResult> TextBuffer::FindAll(const std::wstring& searchText, bool matchCase, bool wholeWord) const {
    std::vector<SearchResult> results;
    
    if (searchText.empty()) {
        return results;
    }
    
    for (size_t line = 0; line < m_lines.size(); ++line) {
        const std::wstring& lineText = m_lines[line].content;
        
        for (size_t pos = 0; pos < lineText.length(); ) {
            size_t found = std::wstring::npos;
            
            if (matchCase) {
                found = lineText.find(searchText, pos);
            } else {
                std::wstring lowerLine = lineText;
                std::wstring lowerSearch = searchText;
                std::transform(lowerLine.begin(), lowerLine.end(), lowerLine.begin(), ::towlower);
                std::transform(lowerSearch.begin(), lowerSearch.end(), lowerSearch.begin(), ::towlower);
                found = lowerLine.find(lowerSearch, pos);
            }
            
            if (found == std::wstring::npos) {
                break;
            }
            
            if (!wholeWord || IsWordBoundary(lineText, found) && IsWordBoundary(lineText, found + searchText.length())) {
                results.push_back({line, found, searchText.length()});
            }
            
            pos = found + 1;
        }
    }
    
    return results;
}

TextBuffer::SearchResult TextBuffer::FindNext(const std::wstring& searchText, size_t startLine, size_t startColumn, bool matchCase, bool wholeWord) const {
    if (searchText.empty() || startLine >= m_lines.size()) {
        return {SIZE_MAX, SIZE_MAX, 0};
    }
    
    // Search from current position to end
    for (size_t line = startLine; line < m_lines.size(); ++line) {
        const std::wstring& lineText = m_lines[line].content;
        size_t startPos = (line == startLine) ? startColumn : 0;
        
        if (MatchesAtPosition(lineText, searchText, startPos, matchCase, wholeWord)) {
            return {line, startPos, searchText.length()};
        }
        
        for (size_t pos = startPos + 1; pos < lineText.length(); ++pos) {
            if (MatchesAtPosition(lineText, searchText, pos, matchCase, wholeWord)) {
                return {line, pos, searchText.length()};
            }
        }
    }
    
    // Wrap around search from beginning
    for (size_t line = 0; line <= startLine; ++line) {
        const std::wstring& lineText = m_lines[line].content;
        size_t endPos = (line == startLine) ? startColumn : lineText.length();
        
        for (size_t pos = 0; pos < endPos; ++pos) {
            if (MatchesAtPosition(lineText, searchText, pos, matchCase, wholeWord)) {
                return {line, pos, searchText.length()};
            }
        }
    }
    
    return {SIZE_MAX, SIZE_MAX, 0};
}

bool TextBuffer::IsValidPosition(size_t line, size_t column) const {
    if (line >= m_lines.size()) {
        return false;
    }
    
    return column <= m_lines[line].content.length();
}

size_t TextBuffer::GetLineLength(size_t line) const {
    if (line < m_lines.size()) {
        return m_lines[line].content.length();
    }
    return 0;
}

std::pair<size_t, size_t> TextBuffer::GetWordBounds(size_t line, size_t column) const {
    if (line >= m_lines.size()) {
        return {column, column};
    }
    
    const std::wstring& lineText = m_lines[line].content;
    if (column >= lineText.length()) {
        return {lineText.length(), lineText.length()};
    }
    
    // Find word start
    size_t start = column;
    while (start > 0 && (std::iswalnum(lineText[start - 1]) || lineText[start - 1] == L'_')) {
        --start;
    }
    
    // Find word end
    size_t end = column;
    while (end < lineText.length() && (std::iswalnum(lineText[end]) || lineText[end] == L'_')) {
        ++end;
    }
    
    return {start, end};
}

void TextBuffer::EnsureLineExists(size_t line) {
    while (m_lines.size() <= line) {
        m_lines.emplace_back(L"");
    }
}

void TextBuffer::SplitLines(const std::wstring& text, std::vector<std::wstring>& outLines) const {
    outLines.clear();
    
    std::wstring currentLine;
    for (size_t i = 0; i < text.length(); ++i) {
        wchar_t ch = text[i];
        
        if (ch == L'\r') {
            // Handle \r\n or just \r
            if (i + 1 < text.length() && text[i + 1] == L'\n') {
                ++i;  // Skip the \n
            }
            outLines.push_back(currentLine);
            currentLine.clear();
        } else if (ch == L'\n') {
            outLines.push_back(currentLine);
            currentLine.clear();
        } else {
            currentLine += ch;
        }
    }
    
    // Add the last line (even if empty)
    outLines.push_back(currentLine);
}

void TextBuffer::ApplyUndoAction(const UndoAction& action, bool isUndo) {
    // Temporarily disable undo tracking to avoid infinite recursion
    auto undoStack = std::move(m_undoStack);
    auto redoStack = std::move(m_redoStack);
    
    if (isUndo) {
        // Reverse the action
        switch (action.type) {
            case UndoAction::Insert:
                DeleteText(action.startLine, action.startColumn, action.endLine, action.endColumn);
                break;
            case UndoAction::Delete:
                InsertText(action.startLine, action.startColumn, action.originalText);
                break;
            case UndoAction::Replace:
                ReplaceText(action.startLine, action.startColumn, action.endLine, action.endColumn, action.originalText);
                break;
        }
    } else {
        // Replay the action
        switch (action.type) {
            case UndoAction::Insert:
                InsertText(action.startLine, action.startColumn, action.text);
                break;
            case UndoAction::Delete:
                DeleteText(action.startLine, action.startColumn, action.endLine, action.endColumn);
                break;
            case UndoAction::Replace:
                ReplaceText(action.startLine, action.startColumn, action.endLine, action.endColumn, action.text);
                break;
        }
    }
    
    // Restore undo/redo stacks
    m_undoStack = std::move(undoStack);
    m_redoStack = std::move(redoStack);
}

void TextBuffer::TrimUndoStack() {
    if (m_undoStack.size() > MAX_UNDO_STACK_SIZE) {
        m_undoStack.erase(m_undoStack.begin(), m_undoStack.begin() + (m_undoStack.size() - MAX_UNDO_STACK_SIZE));
    }
}

bool TextBuffer::MatchesAtPosition(const std::wstring& text, const std::wstring& searchText, size_t pos, bool matchCase, bool wholeWord) const {
    if (pos + searchText.length() > text.length()) {
        return false;
    }
    
    std::wstring textPart = text.substr(pos, searchText.length());
    
    if (!matchCase) {
        std::transform(textPart.begin(), textPart.end(), textPart.begin(), ::towlower);
        std::wstring lowerSearch = searchText;
        std::transform(lowerSearch.begin(), lowerSearch.end(), lowerSearch.begin(), ::towlower);
        
        if (textPart != lowerSearch) {
            return false;
        }
    } else {
        if (textPart != searchText) {
            return false;
        }
    }
    
    if (wholeWord) {
        return IsWordBoundary(text, pos) && IsWordBoundary(text, pos + searchText.length());
    }
    
    return true;
}

bool TextBuffer::IsWordBoundary(const std::wstring& text, size_t pos) const {
    if (pos == 0 || pos >= text.length()) {
        return true;
    }
    
    wchar_t prevChar = text[pos - 1];
    wchar_t currChar = text[pos];
    
    bool prevIsAlnum = std::iswalnum(prevChar) || prevChar == L'_';
    bool currIsAlnum = std::iswalnum(currChar) || currChar == L'_';
    
    return prevIsAlnum != currIsAlnum;
}