record Address {
    string city;
}

record Person {
    int id;
    string name;
    float score;
    bool active;
    Address address;
}

int globalCount;

fn showPerson(Person person) {
    string label;
    label = person.name;
    Print(label);
}

run {
    table<Person> people;
    table<Person> selected;
    Person person;
    int count;
    float threshold;
    bool enabled;
    string title;

    person = Person { id: 1, name: "Ada", score: 9.5, active: true, address: Address { city: "Iasi" } };
    count = 2 + 3 * 4;
    threshold = -1.5;
    enabled = !(count < 2) and (person.active or false);
    title = "People";
    insert people = person;
    update people set score = score + 0.5, active = true where id >= 1 and active == false;
    update people set name = "Ada Lovelace";
    delete people where score > threshold;
    selected = select id, name, address from people where active == true;
    select id, name from people;
    Show(selected);
    showPerson(person);
    foreach (row in people) {
        Print(row.name);
        if (row.score >= threshold) {
            Print(row.id);
        } else {
            Print(title);
        }
    }
}
