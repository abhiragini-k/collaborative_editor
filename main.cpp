#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <list>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

class EditorError : public runtime_error {
public:
    explicit EditorError(const string& message) : runtime_error(message) {}
};

class TextBuffer {
    string text;

public:
    explicit TextBuffer(const string& initialText = "") : text(initialText) {}

    const string& getText() const {
        return text;
    }

    int length() const {
        return static_cast<int>(text.length());
    }

    void setText(const string& newText) {
        text = newText;
    }

    void insert(int position, const string& value) {
        if (position < 0 || position > length()) {
            throw EditorError("Invalid insert position.");
        }
        text.insert(position, value);
    }

    string remove(int position, int count) {
        if (position < 0 || count < 0 || position + count > length()) {
            throw EditorError("Invalid delete range.");
        }
        string removedText = text.substr(position, count);
        text.erase(position, count);
        return removedText;
    }

    string replace(int position, int count, const string& newText) {
        if (position < 0 || count < 0 || position + count > length()) {
            throw EditorError("Invalid replace range.");
        }
        string oldText = text.substr(position, count);
        text.replace(position, count, newText);
        return oldText;
    }
};

class Command {
protected:
    int position;
    int timeStamp;

public:
    Command(int position, int timeStamp)
        : position(position), timeStamp(timeStamp) {}

    virtual ~Command() = default;
    virtual void execute(TextBuffer& buffer) = 0;
    virtual void undo(TextBuffer& buffer) = 0;
    virtual string getType() const = 0;
    virtual string getDescription() const = 0;
    virtual int affectedLength() const = 0;

    int getPosition() const {
        return position;
    }

    int getTimeStamp() const {
        return timeStamp;
    }
};

class InsertCommand : public Command {
    string insertedText;

public:
    InsertCommand(int position, const string& text, int timeStamp)
        : Command(position, timeStamp), insertedText(text) {}

    void execute(TextBuffer& buffer) override {
        buffer.insert(position, insertedText);
    }

    void undo(TextBuffer& buffer) override {
        buffer.remove(position, static_cast<int>(insertedText.length()));
    }

    string getType() const override {
        return "INSERT";
    }

    string getDescription() const override {
        return "INSERT \"" + insertedText + "\" at position " + to_string(position);
    }

    int affectedLength() const override {
        return insertedText.empty() ? 1 : static_cast<int>(insertedText.length());
    }

};

class DeleteCommand : public Command {
    int count;
    string deletedText;

public:
    DeleteCommand(int position, int count, int timeStamp)
        : Command(position, timeStamp), count(count) {}

    void execute(TextBuffer& buffer) override {
        deletedText = buffer.remove(position, count);
    }

    void undo(TextBuffer& buffer) override {
        buffer.insert(position, deletedText);
    }

    string getType() const override {
        return "DELETE";
    }

    string getDescription() const override {
        return "DELETE " + to_string(count) + " character(s) at position " +
               to_string(position);
    }

    int affectedLength() const override {
        return count;
    }

};

class ReplaceCommand : public Command {
    int count;
    string newText;
    string oldText;

public:
    ReplaceCommand(int position, int count, const string& text, int timeStamp)
        : Command(position, timeStamp), count(count), newText(text) {}

    void execute(TextBuffer& buffer) override {
        oldText = buffer.replace(position, count, newText);
    }

    void undo(TextBuffer& buffer) override {
        buffer.replace(position, static_cast<int>(newText.length()), oldText);
    }

    string getType() const override {
        return "REPLACE";
    }

    string getDescription() const override {
        return "REPLACE " + to_string(count) + " character(s) at position " +
               to_string(position) + " with \"" + newText + "\"";
    }

    int affectedLength() const override {
        return max(count, static_cast<int>(newText.length()));
    }

};

template <class T>
class SimpleStack {
    vector<T> items;

public:
    void push(const T& item) {
        items.push_back(item);
    }

    T pop() {
        if (items.empty()) {
            throw EditorError("Stack is empty.");
        }
        T item = items.back();
        items.pop_back();
        return item;
    }

    T top() const {
        if (items.empty()) {
            throw EditorError("Stack is empty.");
        }
        return items.back();
    }

    bool empty() const {
        return items.empty();
    }

    int size() const {
        return static_cast<int>(items.size());
    }

    void clear() {
        items.clear();
    }
};

template <class T>
class CommandHistory {
    SimpleStack<T> undoStack;
    SimpleStack<T> redoStack;

public:
    void add(const T& command) {
        undoStack.push(command);
        redoStack.clear();
    }

    T moveToRedo() {
        T command = undoStack.pop();
        redoStack.push(command);
        return command;
    }

    T moveToUndo() {
        T command = redoStack.pop();
        undoStack.push(command);
        return command;
    }

    void clearRedo() {
        redoStack.clear();
    }

    void clear() {
        undoStack.clear();
        redoStack.clear();
    }

    int undoCount() const {
        return undoStack.size();
    }

    int redoCount() const {
        return redoStack.size();
    }
};

struct EditRecord {
    char user;
    shared_ptr<Command> command;
    bool conflict;
};

class CollaborativeEditor {
    TextBuffer buffer;
    string documentFileName;
    CommandHistory<shared_ptr<Command>> historyA;
    CommandHistory<shared_ptr<Command>> historyB;
    SimpleStack<EditRecord> globalUndo;
    SimpleStack<EditRecord> globalRedo;
    list<string> activityLog;
    int clock = 0;

    void writeDocumentFile() const {
        ofstream file(documentFileName);
        if (!file) {
            throw EditorError("Could not update document file.");
        }
        file << buffer.getText();
        if (!file) {
            throw EditorError("Error while writing document file.");
        }
    }

    CommandHistory<shared_ptr<Command>>& historyOf(char user) {
        if (user == 'A' || user == 'a') {
            return historyA;
        }
        if (user == 'B' || user == 'b') {
            return historyB;
        }
        throw EditorError("User must be A or B.");
    }

    static char normalizedUser(char user) {
        if (user == 'a') return 'A';
        if (user == 'b') return 'B';
        if (user == 'A' || user == 'B') return user;
        throw EditorError("User must be A or B.");
    }

    bool rangesOverlap(const Command& first, const Command& second) const {
        int firstStart = first.getPosition();
        int firstEnd = firstStart + first.affectedLength();
        int secondStart = second.getPosition();
        int secondEnd = secondStart + second.affectedLength();
        return firstStart < secondEnd && secondStart < firstEnd;
    }

    bool hasConflict(char user, const shared_ptr<Command>& command) const {
        if (globalUndo.empty()) {
            return false;
        }
        EditRecord previous = globalUndo.top();
        return previous.user != user &&
               rangesOverlap(*previous.command, *command);
    }

    void clearRedoAfterNewEdit() {
        globalRedo.clear();
        historyA.clearRedo();
        historyB.clearRedo();
    }

    void perform(char user, const shared_ptr<Command>& command, bool show = true) {
        user = normalizedUser(user);
        bool conflict = hasConflict(user, command);

        command->execute(buffer);
        writeDocumentFile();
        clearRedoAfterNewEdit();
        historyOf(user).add(command);
        globalUndo.push({user, command, conflict});

        string line = "[User " + string(1, user) + "] " + command->getDescription();
        if (conflict) {
            line += "  <CONFLICT: latest edit wins>";
        }
        activityLog.push_back(line);

        if (show) {
            cout << '\n' << line << '\n';
            displayState();
            cout << "  File updated: " << documentFileName << '\n';
        }
    }

public:
    explicit CollaborativeEditor(
        const string& initialText = "",
        const string& fileName = "shared_document.txt")
        : buffer(initialText), documentFileName(fileName) {
        writeDocumentFile();
    }

    void insert(char user, int position, const string& text, bool show = true) {
        perform(user, make_shared<InsertCommand>(position, text, ++clock), show);
    }

    void remove(char user, int position, int count, bool show = true) {
        perform(user, make_shared<DeleteCommand>(position, count, ++clock), show);
    }

    void replace(char user, int position, int count,
                 const string& text, bool show = true) {
        perform(user, make_shared<ReplaceCommand>(
            position, count, text, ++clock), show);
    }

    void undo(char user, bool show = true) {
        user = normalizedUser(user);
        if (globalUndo.empty()) {
            throw EditorError("Nothing to undo.");
        }

        EditRecord latest = globalUndo.top();
        if (latest.user != user) {
            throw EditorError(
                "User " + string(1, user) +
                " cannot undo because User " + string(1, latest.user) +
                " made the latest shared edit.");
        }

        globalUndo.pop();
        historyOf(user).moveToRedo();
        latest.command->undo(buffer);
        writeDocumentFile();
        globalRedo.push(latest);
        activityLog.push_back("[User " + string(1, user) + "] UNDO " +
                              latest.command->getType());

        if (show) {
            cout << "\n[User " << user << "] UNDO "
                 << latest.command->getType() << '\n';
            displayState();
            cout << "  File updated: " << documentFileName << '\n';
        }
    }

    void redo(char user, bool show = true) {
        user = normalizedUser(user);
        if (globalRedo.empty()) {
            throw EditorError("Nothing to redo.");
        }

        EditRecord latest = globalRedo.top();
        if (latest.user != user) {
            throw EditorError(
                "User " + string(1, user) +
                " cannot redo the latest undone edit.");
        }

        globalRedo.pop();
        historyOf(user).moveToUndo();
        latest.command->execute(buffer);
        writeDocumentFile();
        globalUndo.push(latest);
        activityLog.push_back("[User " + string(1, user) + "] REDO " +
                              latest.command->getType());

        if (show) {
            cout << "\n[User " << user << "] REDO "
                 << latest.command->getType() << '\n';
            displayState();
            cout << "  File updated: " << documentFileName << '\n';
        }
    }

    void displayState() const {
        cout << "  Shared document: \"" << buffer.getText() << "\"\n"
             << "  Document file: " << documentFileName << '\n'
             << "  User A stacks: undo=" << historyA.undoCount()
             << ", redo=" << historyA.redoCount() << '\n'
             << "  User B stacks: undo=" << historyB.undoCount()
             << ", redo=" << historyB.redoCount() << '\n';
    }

    void displayLog() const {
        cout << "\n========== ACTIVITY LOG ==========\n";
        if (activityLog.empty()) {
            cout << "No activity yet.\n";
            return;
        }

        int number = 1;
        for (auto iterator = activityLog.begin();
             iterator != activityLog.end(); ++iterator) {
            cout << number++ << ". " << *iterator << '\n';
        }
    }

    void saveSession(const string& fileName) const {
        ofstream file(fileName);
        if (!file) {
            throw EditorError("Could not open file for writing.");
        }

        file << "COLLAB_EDITOR 1\n";
        file << quoted(buffer.getText()) << '\n';
        file << activityLog.size() << '\n';
        for (const string& line : activityLog) {
            file << quoted(line) << '\n';
        }

        if (!file) {
            throw EditorError("Error while saving session.");
        }
        cout << "\nSession summary saved to " << fileName << '\n';
    }

    void loadSession(const string& fileName) {
        ifstream file(fileName);
        if (!file) {
            throw EditorError("Could not open file for reading.");
        }

        string heading;
        int version;
        file >> heading >> version;
        if (heading != "COLLAB_EDITOR" || version != 1) {
            throw EditorError("Invalid session file format.");
        }

        string savedText;
        file >> quoted(savedText);
        int logSize;
        file >> logSize;

        list<string> loadedLog;
        for (int i = 0; i < logSize; ++i) {
            string line;
            file >> quoted(line);
            loadedLog.push_back(line);
        }
        if (!file) {
            throw EditorError("Session file is incomplete.");
        }

        buffer.setText(savedText);
        writeDocumentFile();
        activityLog = loadedLog;
        historyA.clear();
        historyB.clear();
        globalUndo.clear();
        globalRedo.clear();

        cout << "\nSession summary loaded from " << fileName << '\n';
        displayState();
        displayLog();
    }

    const string& text() const {
        return buffer.getText();
    }

    void runDemo() {
        buffer.setText("Hello World");
        writeDocumentFile();
        historyA.clear();
        historyB.clear();
        globalUndo.clear();
        globalRedo.clear();
        activityLog.clear();
        clock = 0;

        cout << "\n=== TWO-USER TEXT EDITOR SIMULATION ===\n"
             << "Real document file: " << documentFileName << '\n'
             << "Starting document: \"" << buffer.getText() << "\"\n";

        insert('A', 11, "!");
        replace('B', 6, 5, "C++");
        insert('A', 6, "Amazing ");
        undo('A');
        redo('A');

        cout << "\n--- Conflict demonstration ---\n";
        replace('B', 6, 7, "Great");
        replace('A', 6, 5, "Good");

        displayLog();
        saveSession("demo_session.txt");

        cout << "\nFinal document: \"" << buffer.getText() << "\"\n";
    }

    void menu() {
        while (true) {
            cout << "\n=============== MENU ===============\n"
                 << "1. Run automatic simulation\n"
                 << "2. Insert text\n"
                 << "3. Delete text\n"
                 << "4. Replace text\n"
                 << "5. Undo\n"
                 << "6. Redo\n"
                 << "7. Display document and stacks\n"
                 << "8. Display activity log\n"
                 << "9. Save session summary\n"
                 << "10. Load session summary\n"
                 << "0. Exit\n"
                 << "Choice: ";

            int choice;
            if (!(cin >> choice)) {
                cin.clear();
                cin.ignore(10000, '\n');
                cout << "Please enter a number.\n";
                continue;
            }

            if (choice == 0) {
                cout << "Goodbye.\n";
                break;
            }

            try {
                if (choice == 1) {
                    runDemo();
                } else if (choice >= 2 && choice <= 6) {
                    char user;
                    cout << "User (A/B): ";
                    cin >> user;

                    if (choice == 2) {
                        int position;
                        string text;
                        cout << "Position: ";
                        cin >> position;
                        cout << "Text: ";
                        cin >> ws;
                        getline(cin, text);
                        insert(user, position, text);
                    } else if (choice == 3) {
                        int position;
                        int count;
                        cout << "Position and number of characters: ";
                        cin >> position >> count;
                        remove(user, position, count);
                    } else if (choice == 4) {
                        int position;
                        int count;
                        string text;
                        cout << "Position and number of characters: ";
                        cin >> position >> count;
                        cout << "New text: ";
                        cin >> ws;
                        getline(cin, text);
                        replace(user, position, count, text);
                    } else if (choice == 5) {
                        undo(user);
                    } else {
                        redo(user);
                    }
                } else if (choice == 7) {
                    displayState();
                } else if (choice == 8) {
                    displayLog();
                } else if (choice == 9 || choice == 10) {
                    string fileName;
                    cout << "File name: ";
                    cin >> fileName;
                    if (choice == 9) {
                        saveSession(fileName);
                    } else {
                        loadSession(fileName);
                    }
                } else {
                    cout << "Invalid menu option.\n";
                }
            } catch (const exception& error) {
                cout << "[ERROR] " << error.what() << '\n';
            }
        }
    }
};

void runSelfTests() {
    int passed = 0;

    auto check = [&passed](bool condition, const string& testName) {
        if (!condition) {
            throw EditorError("Test failed: " + testName);
        }
        cout << "[PASS] " << testName << '\n';
        passed++;
    };

    CollaborativeEditor editor("abc", "self_test_document.txt");
    editor.insert('A', 1, "X", false);
    check(editor.text() == "aXbc", "insert");

    editor.undo('A', false);
    check(editor.text() == "abc", "undo");

    editor.redo('A', false);
    check(editor.text() == "aXbc", "redo");

    editor.replace('B', 2, 1, "Y", false);
    check(editor.text() == "aXYc", "replace");

    editor.remove('A', 1, 1, false);
    check(editor.text() == "aYc", "delete");

    bool errorCaught = false;
    try {
        editor.insert('A', 100, "wrong", false);
    } catch (const EditorError&) {
        errorCaught = true;
    }
    check(errorCaught, "invalid position exception");

    cout << "All " << passed << " tests passed.\n";
}

int main(int argumentCount, char* arguments[]) {
    try {
        if (argumentCount > 1 && string(arguments[1]) == "--self-test") {
            runSelfTests();
        } else {
            CollaborativeEditor editor("Hello World", "shared_document.txt");
            if (argumentCount > 1 && string(arguments[1]) == "--demo") {
                editor.runDemo();
            } else {
                editor.menu();
            }
        }
    } catch (const exception& error) {
        cerr << "Fatal error: " << error.what() << '\n';
        return 1;
    }

    return 0;
}
