record Product {
    int id;
    string name;
    float price;
    bool available;
}

fn discount(record Product item, float amount) {
    float newPrice;
    newPrice = item.price - amount;
    item.price = newPrice;
}

run {
    table<Product> products;
    table<Product> affordable;
    record Product p;
    int count;

    p = Product { id: 1, name: "Notebook", price: 4.5, available: true };
    insert products = p;
    insert products = Product { id: 2, name: "Pen", price: 1.25, available: true };
    discount(p, 0.5);
    update products set price = price * 0.9 where available == true;
    update products set available = true;
    affordable = select id, name, price from products where price < 5.0;
    select id, name from products;
    Show(affordable);
    foreach (p in products) {
        Print(p.name);
    }
    delete products where available == false;
    delete affordable;
    if (products != affordable) {
        Print("The tables contain different rows");
    } else {
        Print("The tables match");
    }
}
