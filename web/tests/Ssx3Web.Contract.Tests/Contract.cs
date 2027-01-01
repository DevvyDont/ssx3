using System.Text.Json;
using System.Text.RegularExpressions;

namespace Ssx3Web.Contract.Tests;

/// <summary>
/// Round WB1: web/contracts/internal-api.json and a validator for the JSON Schema keywords it may use (its
/// README.md lists them). Strict: an object field the schema doesn't list is an error unless the schema says
/// <c>additionalProperties: true</c>, so a field the hub adds fails here until the contract lists it.
/// </summary>
internal sealed class Contract
{
    /// <summary>The schema keywords the contract may use.</summary>
    internal static readonly HashSet<string> Keywords =
    [
        "type", "properties", "required", "additionalProperties", "items", "enum", "pattern", "minimum", "maximum",
        "minLength", "maxLength", "anyOf", "$ref", "description",
    ];

    private readonly JsonElement root;

    private Contract(JsonDocument doc, string path)
    {
        root = doc.RootElement;
        Path = path;
    }

    /// <summary>The contract file.</summary>
    internal string Path { get; }

    /// <summary>The contract's schemas by name.</summary>
    internal JsonElement Schemas => root.GetProperty("components").GetProperty("schemas");

    /// <summary>Loads web/contracts/internal-api.json.</summary>
    internal static Contract Load()
    {
        var path = System.IO.Path.Combine(Repo.Web, "contracts", "internal-api.json");
        return new Contract(JsonDocument.Parse(File.ReadAllText(path)), path);
    }

    /// <summary>Every operation: its id, method and path.</summary>
    internal IEnumerable<(string Id, string Method, string Path, JsonElement Op)> Operations()
    {
        foreach (var path in root.GetProperty("paths").EnumerateObject())
        {
            foreach (var op in path.Value.EnumerateObject())
            {
                yield return (op.Value.GetProperty("operationId").GetString()!, op.Name.ToUpperInvariant(),
                    path.Name, op.Value);
            }
        }
    }

    /// <summary>The schema of <paramref name="operationId"/>'s reply with <paramref name="status"/>, or null for
    /// a reply without a body (304). Fails when the contract lists no such reply.</summary>
    internal JsonElement? ReplySchema(string operationId, int status)
    {
        var op = Operations().Single(o => o.Id == operationId).Op;
        var code = status.ToString(System.Globalization.CultureInfo.InvariantCulture);
        if (!op.GetProperty("responses").TryGetProperty(code, out var reply))
        {
            throw new InvalidOperationException($"{operationId}: the contract lists no {status} reply");
        }
        reply = Resolve(reply);
        return reply.TryGetProperty("content", out var content)
            ? content.GetProperty("application/json").GetProperty("schema")
            : null;
    }

    /// <summary>Validates <paramref name="value"/> against <paramref name="schema"/>; returns the errors.</summary>
    internal List<string> Validate(JsonElement value, JsonElement schema)
    {
        var errors = new List<string>();
        Check(value, schema, "$", errors);
        return errors;
    }

    /// <summary>The contract's own problems: unknown keywords and references that don't resolve.</summary>
    internal List<string> SelfCheck()
    {
        var problems = new List<string>();
        foreach (var schema in Schemas.EnumerateObject())
        {
            Walk(schema.Value, "#/components/schemas/" + schema.Name, problems);
        }
        foreach (var (id, _, _, op) in Operations())
        {
            foreach (var p in Items(op, "parameters"))
            {
                var param = Resolve(p);
                Walk(param.GetProperty("schema"), id + " parameter " + param.GetProperty("name"), problems);
            }
            if (op.TryGetProperty("requestBody", out var body))
            {
                Walk(body.GetProperty("content").GetProperty("application/json").GetProperty("schema"),
                    id + " body", problems);
            }
            foreach (var reply in op.GetProperty("responses").EnumerateObject())
            {
                var r = Resolve(reply.Value);
                if (r.TryGetProperty("content", out var content))
                {
                    Walk(content.GetProperty("application/json").GetProperty("schema"), id + " " + reply.Name,
                        problems);
                }
            }
        }
        return problems;
    }

    private void Walk(JsonElement schema, string where, List<string> problems)
    {
        foreach (var k in schema.EnumerateObject())
        {
            if (!Keywords.Contains(k.Name))
            {
                problems.Add($"{where}: keyword {k.Name} is not in the contract's subset");
            }
        }
        if (schema.TryGetProperty("$ref", out var r) && !TryRef(r.GetString()!, out _))
        {
            problems.Add($"{where}: $ref {r} does not resolve");
        }
        if (schema.TryGetProperty("pattern", out var pattern))
        {
            try
            {
                _ = new Regex(pattern.GetString()!);
            }
            catch (ArgumentException e)
            {
                problems.Add($"{where}: pattern: {e.Message}");
            }
        }
        if (schema.TryGetProperty("properties", out var props))
        {
            foreach (var p in props.EnumerateObject())
            {
                Walk(p.Value, where + "." + p.Name, problems);
            }
            foreach (var req in Items(schema, "required"))
            {
                if (!props.TryGetProperty(req.GetString()!, out _))
                {
                    problems.Add($"{where}: required {req} is not a property");
                }
            }
        }
        if (schema.TryGetProperty("items", out var items))
        {
            Walk(items, where + "[]", problems);
        }
        foreach (var branch in Items(schema, "anyOf"))
        {
            Walk(branch, where + " anyOf", problems);
        }
    }

    private bool TryRef(string reference, out JsonElement target)
    {
        target = default;
        if (!reference.StartsWith("#/", StringComparison.Ordinal))
        {
            return false;
        }
        var node = root;
        foreach (var part in reference[2..].Split('/'))
        {
            if (node.ValueKind != JsonValueKind.Object || !node.TryGetProperty(part, out node))
            {
                return false;
            }
        }
        target = node;
        return true;
    }

    private JsonElement Resolve(JsonElement element) =>
        element.TryGetProperty("$ref", out var r) && TryRef(r.GetString()!, out var target) ? target : element;

    private void Check(JsonElement value, JsonElement schema, string at, List<string> errors)
    {
        if (schema.TryGetProperty("$ref", out _))
        {
            Check(value, Resolve(schema), at, errors);
            return;
        }
        if (schema.TryGetProperty("anyOf", out var any))
        {
            if (!any.EnumerateArray().Any(branch => Validate(value, branch).Count == 0))
            {
                var last = Validate(value, any.EnumerateArray().Last());
                errors.Add($"{at}: matches no anyOf branch ({string.Join("; ", last.Take(3))})");
            }
            return;
        }
        if (schema.TryGetProperty("type", out var type))
        {
            var types = type.ValueKind == JsonValueKind.Array
                ? type.EnumerateArray().Select(t => t.GetString()!).ToList()
                : [type.GetString()!];
            if (!types.Any(t => IsType(value, t)))
            {
                errors.Add($"{at}: {value.ValueKind} where the contract has {string.Join(" or ", types)}");
                return;
            }
        }
        if (schema.TryGetProperty("enum", out var choices)
            && !choices.EnumerateArray().Any(c => c.GetRawText() == value.GetRawText()))
        {
            errors.Add($"{at}: {value.GetRawText()} is not one of {choices.GetRawText()}");
        }
        if (value.ValueKind == JsonValueKind.String)
        {
            var text = value.GetString()!;
            if (schema.TryGetProperty("pattern", out var pattern) && !Regex.IsMatch(text, pattern.GetString()!))
            {
                errors.Add($"{at}: \"{text}\" does not match {pattern}");
            }
            if (schema.TryGetProperty("minLength", out var min) && text.Length < min.GetInt32())
            {
                errors.Add($"{at}: shorter than {min}");
            }
            if (schema.TryGetProperty("maxLength", out var max) && text.Length > max.GetInt32())
            {
                errors.Add($"{at}: longer than {max}");
            }
        }
        if (value.ValueKind == JsonValueKind.Number)
        {
            var n = value.GetDouble();
            if (schema.TryGetProperty("minimum", out var min) && n < min.GetDouble())
            {
                errors.Add($"{at}: {n} is below {min}");
            }
            if (schema.TryGetProperty("maximum", out var max) && n > max.GetDouble())
            {
                errors.Add($"{at}: {n} is above {max}");
            }
        }
        if (value.ValueKind == JsonValueKind.Object)
        {
            var props = schema.TryGetProperty("properties", out var p) ? p : default;
            var extra = schema.TryGetProperty("additionalProperties", out var ap) && ap.ValueKind == JsonValueKind.True;
            foreach (var field in value.EnumerateObject())
            {
                if (props.ValueKind == JsonValueKind.Object && props.TryGetProperty(field.Name, out var sub))
                {
                    Check(field.Value, sub, at + "." + field.Name, errors);
                }
                else if (ap.ValueKind == JsonValueKind.Object)      // (a map: every other field by this schema)
                {
                    Check(field.Value, ap, at + "." + field.Name, errors);
                }
                else if (!extra)
                {
                    errors.Add($"{at}.{field.Name}: a field the contract does not list");
                }
            }
            foreach (var req in Items(schema, "required"))
            {
                if (!value.TryGetProperty(req.GetString()!, out _))
                {
                    errors.Add($"{at}: the required field {req} is missing");
                }
            }
        }
        if (value.ValueKind == JsonValueKind.Array && schema.TryGetProperty("items", out var items))
        {
            var i = 0;
            foreach (var item in value.EnumerateArray())
            {
                Check(item, items, $"{at}[{i++}]", errors);
            }
        }
    }

    private static IEnumerable<JsonElement> Items(JsonElement element, string name) =>
        element.TryGetProperty(name, out var list) ? list.EnumerateArray() : [];

    private static bool IsType(JsonElement value, string type) => type switch
    {
        "null" => value.ValueKind == JsonValueKind.Null,
        "boolean" => value.ValueKind is JsonValueKind.True or JsonValueKind.False,
        "integer" => value.ValueKind == JsonValueKind.Number && value.TryGetInt64(out _),
        "number" => value.ValueKind == JsonValueKind.Number,
        "string" => value.ValueKind == JsonValueKind.String,
        "array" => value.ValueKind == JsonValueKind.Array,
        "object" => value.ValueKind == JsonValueKind.Object,
        _ => throw new InvalidOperationException("unknown type " + type),
    };
}
